/*
* Copyright (c) 2026, NVIDIA CORPORATION. All rights reserved.
*
* Permission is hereby granted, free of charge, to any person obtaining a
* copy of this software and associated documentation files (the "Software"),
* to deal in the Software without restriction, including without limitation
* the rights to use, copy, modify, merge, publish, distribute, sublicense,
* and/or sell copies of the Software, and to permit persons to whom the
* Software is furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in
* all copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
* THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
* FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
* DEALINGS IN THE SOFTWARE.
*/
#include "rtx_point_instancer_system.h"

#include "dxvk_device.h"
#include "rtx_render/rtx_shader_manager.h"
#include "dxvk_scoped_annotation.h"
#include "dxvk_context.h"
#include "rtx_context.h"
#include "rtx_imgui.h"
#include "rtx_materials.h"
#include "rtx_options.h"

#include <rtx_shaders/point_instancer_culling.h>

#include <algorithm>
#include <cstring>

namespace dxvk {

  namespace {
    class PointInstancerCullingShader : public ManagedShader {
      SHADER_SOURCE(PointInstancerCullingShader, VK_SHADER_STAGE_COMPUTE_BIT, point_instancer_culling)

      BEGIN_PARAMETER()
        CONSTANT_BUFFER(POINT_INSTANCER_CULLING_BINDING_CONSTANTS)
        STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_TRANSFORMS_INPUT)
        RW_STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_INSTANCE_BUFFER)
        RW_STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_SURFACE_BUFFER)
        RW_STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_MATERIAL_BUFFER)
        STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_BATCHES)
        STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_THREAD_BATCH)
        STRUCTURED_BUFFER(POINT_INSTANCER_CULLING_BINDING_SURFACE_TEMPLATES)
      END_PARAMETER()
    };

    PREWARM_SHADER_PIPELINE(PointInstancerCullingShader);
  }

  RtxPointInstancerSystem::RtxPointInstancerSystem(DxvkDevice* device)
    : CommonDeviceObject(device) { }

  void RtxPointInstancerSystem::showImguiSettings() {
    if (RemixGui::CollapsingHeader("Point Instancer Culling")) {
      ImGui::PushID("rtx_point_instancer");
      ImGui::Dummy({ 0, 2 });
      ImGui::Indent();

      RemixGui::Checkbox("Enable Culling", &enableObject());
      ImGui::BeginDisabled(!enable());

      RemixGui::DragFloat("Culling Radius", &cullingRadiusObject(), 10.f, fadeStartRadius(), 100000.f, "%.0f");
      RemixGui::DragFloat("Fade Start Radius", &fadeStartRadiusObject(), 10.f, 0.f, cullingRadius(), "%.0f");

      ImGui::EndDisabled();

      RemixGui::Checkbox("Cull Host (API) Instancers", &cullHostInstancersObject());
      RemixGui::Checkbox("Single Dispatch For All Batches", &singleDispatchObject());
      RemixGui::Checkbox("Skip Unchanged Uploads", &skipUnchangedUploadsObject());
      ImGui::Unindent();
      ImGui::PopID();
    }
  }

  void RtxPointInstancerSystem::dispatchCulling(
      Rc<DxvkContext> ctx,
      const Rc<DxvkBuffer>& instanceBuffer,
      const Rc<DxvkBuffer>& surfaceBuffer,
      const Rc<DxvkBuffer>& surfaceMaterialBuffer,
      const std::vector<unsigned char>& surfaceRecords,
      const std::vector<PointInstancerBatch>& batches,
      const Vector3& cameraPosition) {
    ScopedGpuProfileZone(ctx, "PointInstancerCulling");

    if (batches.empty()) {
      return;
    }

    const Rc<DxvkDevice>& dev = ctx->getDevice();

    // Allocate constant buffer (once)
    if (m_cb.ptr() == nullptr) {
      DxvkBufferCreateInfo info;
      info.usage  = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
      info.stages = VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
      info.access = VK_ACCESS_TRANSFER_WRITE_BIT;
      info.size   = sizeof(PointInstancerCullingConstants);
      m_cb = dev->createBuffer(info, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                               DxvkMemoryStats::Category::RTXBuffer,
                               "RTX PointInstancer - Constant Buffer");
    }

    // --- Build the frame's batch table, transform list and thread list (CPU) ---
    // With rtx.pointInstancer.singleDispatch all batches share one transform upload and one dispatch. Per-batch
    // uploads and dispatches need a barrier pair between each, and GPU-instanced content can arrive as thousands
    // of small batches.
    const size_t batchCount = batches.size();
    m_batchScratch.clear();
    m_batchScratch.reserve(batchCount);
    m_transformFirstScratch.resize(batchCount);

    const bool cullHost = cullHostInstancers();
    uint32_t threadCount = 0;
    uint32_t transformCount = 0;
    uint32_t templateCount = 0;
    for (size_t i = 0; i < batchCount; ++i) {
      const PointInstancerBatch& batch = batches[i];
      // The SSS twin of a batch (recorded right after it by addPointInstancerBlas) shares its
      // transforms and surface slots: reuse the primary's transforms, and let only the
      // primary write the surface/material slots.
      const bool isTwin = i > 0 &&
        batches[i - 1].transforms == batch.transforms &&
        batches[i - 1].baseSurfaceIndex == batch.baseSurfaceIndex &&
        batches[i - 1].instanceCount == batch.instanceCount;
      if (isTwin) {
        m_transformFirstScratch[i] = m_transformFirstScratch[i - 1];
      } else {
        m_transformFirstScratch[i] = transformCount;
        transformCount += batch.instanceCount;
      }

      PointInstancerCullingBatch gpu {};
      gpu.objectToWorld        = batch.objectToWorld;
      gpu.prevObjectToWorld    = batch.prevObjectToWorld;
      gpu.baseSurfaceIndex     = batch.baseSurfaceIndex;
      gpu.instanceCount        = batch.instanceCount;
      gpu.customIndexFlags     = batch.customIndexFlags;
      gpu.instanceMask         = batch.instanceMask;
      gpu.sbtOffsetAndFlags    = batch.sbtOffsetAndFlags;
      gpu.blasRefLo            = static_cast<uint32_t>(batch.blasReference & 0xFFFFFFFFull);
      gpu.blasRefHi            = static_cast<uint32_t>(batch.blasReference >> 32);
      gpu.instanceBufferOffset = batch.instanceBufferByteOffset;
      gpu.firstThread          = threadCount;
      gpu.firstTransform       = m_transformFirstScratch[i];
      gpu.writeSurfaceData     = isTwin ? 0u : 1u;
      gpu.cullable             = (!batch.fromHost || cullHost) ? 1u : 0u;
      if (!isTwin && batch.instanceCount != 0) {
        gpu.surfaceTemplateIndex = templateCount++;
      }
      m_batchScratch.push_back(gpu);

      threadCount += batch.instanceCount;
    }

    if (threadCount == 0) {
      return;
    }

    const bool skipUnchanged = skipUnchangedUploads();
    const bool batchesUnchanged = skipUnchanged && m_batchesGpu.ptr() != nullptr &&
      m_uploadedBatches.size() == batchCount &&
      memcmp(m_uploadedBatches.data(), m_batchScratch.data(), batchCount * sizeof(PointInstancerCullingBatch)) == 0;
    const bool threadLayoutUnchanged = skipUnchanged && m_uploadedThreadCount == threadCount &&
      m_uploadedBatches.size() == batchCount &&
      std::equal(m_uploadedBatches.begin(), m_uploadedBatches.end(), m_batchScratch.begin(),
        [](const PointInstancerCullingBatch& a, const PointInstancerCullingBatch& b) {
          return a.instanceCount == b.instanceCount;
        });

    const auto ensureBuffer = [&](Rc<DxvkBuffer>& buffer, size_t size, const char* name,
                                  VkBufferUsageFlags extraUsage = 0, VkAccessFlags extraAccess = 0) {
      if (buffer.ptr() == nullptr || buffer->info().size < size) {
        DxvkBufferCreateInfo info;
        info.usage  = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | extraUsage;
        info.stages = VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
        info.access = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT | extraAccess;
        info.size   = align(size + size / 4, 256);
        buffer = dev->createBuffer(info, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                   DxvkMemoryStats::Category::RTXBuffer, name);
        return true;
      }
      return false;
    };

    const size_t transformsSize = size_t(transformCount) * sizeof(Matrix4);
    if (ensureBuffer(m_transformsGpu, transformsSize, "RTX PointInstancer - Packed Transforms")) {
      m_packedRanges.clear();
    }

    const uint32_t frame = dev->getCurrentFrameId();
    size_t uploadedBytes = 0, copiedBytes = 0, reusedBytes = 0;
    if (skipUnchanged) {
      m_packedRanges.resize(batchCount);
    } else {
      m_packedRanges.clear();
      m_transformScratch.resize(transformCount);
    }

    // Keep point-instancer templates separate from the surfaces that the compute pass overwrites.
    // This also lets instance zero update its own motion without racing reads by the other threads.
    const size_t templatesSize = size_t(templateCount) * kSurfaceGPUSize;
    ensureBuffer(m_surfaceTemplatesGpu, templatesSize, "RTX PointInstancer - Surface Templates");
    m_surfaceTemplateScratch.resize(templatesSize);
    for (size_t i = 0; i < batchCount; ++i) {
      const PointInstancerCullingBatch& gpu = m_batchScratch[i];
      if (gpu.writeSurfaceData == 0 || gpu.instanceCount == 0) {
        if (skipUnchanged) {
          m_packedRanges[i] = {};
        }
        continue;
      }

      const PointInstancerBatch& batch = batches[i];
      const auto& source = batch.transforms;
      const size_t bytes = size_t(gpu.instanceCount) * sizeof(Matrix4);
      const size_t offset = size_t(gpu.firstTransform) * sizeof(Matrix4);
      const size_t templateOffset = size_t(gpu.surfaceTemplateIndex) * kSurfaceGPUSize;
      const size_t recordOffset = size_t(batch.baseSurfaceIndex) * kSurfaceGPUSize;
      assert(recordOffset + kSurfaceGPUSize <= surfaceRecords.size());
      memcpy(m_surfaceTemplateScratch.data() + templateOffset, surfaceRecords.data() + recordOffset, kSurfaceGPUSize);

      if (!skipUnchanged) {
        memcpy(m_transformScratch.data() + gpu.firstTransform, source->data(), bytes);
        continue;
      }

      PackedTransformRange& previous = m_packedRanges[i];
      const bool sameRange = previous.first == gpu.firstTransform && previous.count == gpu.instanceCount;
      const bool sameHostContents = batch.fromHost && previous.hostSource != nullptr &&
        previous.hostSource->size() >= gpu.instanceCount && sameRange &&
        memcmp(previous.hostSource->data(), source->data(), bytes) == 0;
      const bool reuse = sameRange && (previous.source.lock() == source || sameHostContents);

      if (batch.fromHost) {
        if (!reuse) {
          ctx->writeToBuffer(m_transformsGpu, offset, bytes, source->data());
          uploadedBytes += bytes;
        }
      } else {
        auto resident = m_residentTransforms.find(source.get());
        if (resident != m_residentTransforms.end()) {
          resident->second.lastUsedFrame = frame;
        }
        if (!reuse) {
          ResidentTransforms& entry = m_residentTransforms[source.get()];
          entry.lastUsedFrame = frame;
          if (entry.source.lock() != source || entry.buffer.ptr() == nullptr) {
            const size_t sourceBytes = source->size() * sizeof(Matrix4);
            ensureBuffer(entry.buffer, sourceBytes, "RTX PointInstancer - Resident Transforms",
                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_ACCESS_TRANSFER_READ_BIT);
            ctx->writeToBuffer(entry.buffer, 0, sourceBytes, source->data());
            entry.source = source;
            uploadedBytes += sourceBytes;
          }
          ctx->copyBuffer(m_transformsGpu, offset, entry.buffer, 0, bytes);
          copiedBytes += bytes;
        }
      }
      if (reuse) {
        reusedBytes += bytes;
      }
      previous = { source, batch.fromHost ? source : nullptr, gpu.firstTransform, gpu.instanceCount };
    }
    if (!skipUnchanged) {
      ctx->writeToBuffer(m_transformsGpu, 0, transformsSize, m_transformScratch.data());
      uploadedBytes = transformsSize;
    }
    ctx->writeToBuffer(m_surfaceTemplatesGpu, 0, templatesSize, m_surfaceTemplateScratch.data());

    const size_t batchesSize = batchCount * sizeof(PointInstancerCullingBatch);
    const size_t threadBatchSize = size_t(threadCount) * sizeof(uint32_t);
    const bool batchRealloc = ensureBuffer(m_batchesGpu, batchesSize, "RTX PointInstancer - Batches");
    const bool threadRealloc = ensureBuffer(m_threadBatchGpu, threadBatchSize, "RTX PointInstancer - Thread Batch");
    if (!batchesUnchanged || batchRealloc) {
      ctx->writeToBuffer(m_batchesGpu, 0, batchesSize, m_batchScratch.data());
      m_uploadedBatches = m_batchScratch;
    }
    if (!threadLayoutUnchanged || threadRealloc) {
      m_threadBatchScratch.resize(threadCount);
      for (size_t i = 0; i < batchCount; ++i) {
        std::fill_n(m_threadBatchScratch.begin() + m_batchScratch[i].firstThread,
                    m_batchScratch[i].instanceCount, static_cast<uint32_t>(i));
      }
      ctx->writeToBuffer(m_threadBatchGpu, 0, threadBatchSize, m_threadBatchScratch.data());
      m_uploadedThreadCount = threadCount;
    }

    const uint32_t checkFrames = RtxOptions::accelIncrementalSelfCheckFrames();
    if (checkFrames != 0 && frame % checkFrames == 0) {
      Logger::info(str::format("[PointInstancerTransforms] frame ", frame, " batches=", batchCount,
        " instances=", threadCount, " uploadedBytes=", uploadedBytes, " copiedBytes=", copiedBytes,
        " reusedBytes=", reusedBytes, " residentArrays=", m_residentTransforms.size()));
    }

    // --- Dispatch ---
    // When culling is disabled, use FLT_MAX so every instance passes the distance test.
    const bool cullingEnabled = enable();
    PointInstancerCullingConstants constants {};
    constants.cameraPosition  = { cameraPosition.x, cameraPosition.y, cameraPosition.z };
    constants.cullingRadius   = cullingEnabled ? cullingRadius() : FLT_MAX;
    constants.fadeStartRadius = cullingEnabled ? fadeStartRadius() : 0.f;

    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_TRANSFORMS_INPUT,
                            DxvkBufferSlice(m_transformsGpu, 0, std::max<size_t>(transformsSize, sizeof(Matrix4))));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_BATCHES, DxvkBufferSlice(m_batchesGpu, 0, batchesSize));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_THREAD_BATCH, DxvkBufferSlice(m_threadBatchGpu, 0, threadBatchSize));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_INSTANCE_BUFFER, DxvkBufferSlice(instanceBuffer));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_SURFACE_BUFFER, DxvkBufferSlice(surfaceBuffer));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_MATERIAL_BUFFER, DxvkBufferSlice(surfaceMaterialBuffer));
    ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_SURFACE_TEMPLATES,
                            DxvkBufferSlice(m_surfaceTemplatesGpu, 0, templatesSize));
    ctx->bindShader(VK_SHADER_STAGE_COMPUTE_BIT, PointInstancerCullingShader::getShader());

    const auto dispatchRange = [&](uint32_t firstThread, uint32_t count) {
      constants.firstThread = firstThread;
      constants.threadCount = count;

      const DxvkBufferSliceHandle cSlice = m_cb->allocSlice();
      ctx->invalidateBuffer(m_cb, cSlice);
      ctx->writeToBuffer(m_cb, 0, sizeof(PointInstancerCullingConstants), &constants);
      ctx->bindResourceBuffer(POINT_INSTANCER_CULLING_BINDING_CONSTANTS, DxvkBufferSlice(m_cb));

      const VkExtent3D workgroups = util::computeBlockCount(
        VkExtent3D { count, 1, 1 },
        VkExtent3D { 64, 1, 1 });
      ctx->dispatch(workgroups.width, workgroups.height, workgroups.depth);
    };

    if (singleDispatch()) {
      dispatchRange(0, threadCount);
    } else {
      // One dispatch per batch (same data, same output).
      for (const PointInstancerCullingBatch& batch : m_batchScratch) {
        if (batch.instanceCount != 0) {
          dispatchRange(batch.firstThread, batch.instanceCount);
        }
      }
    }
  }

  void RtxPointInstancerSystem::garbageCollect() {
    constexpr uint32_t maxIdleFrames = 60;
    const uint32_t frame = m_device->getCurrentFrameId();
    for (auto it = m_residentTransforms.begin(); it != m_residentTransforms.end();) {
      if (it->second.source.expired() || frame - it->second.lastUsedFrame > maxIdleFrames) {
        it = m_residentTransforms.erase(it);
      } else {
        ++it;
      }
    }
  }

  void RtxPointInstancerSystem::clear() {
    // GPU copies and dispatches already track their buffers on the command list.
    m_residentTransforms.clear();
    m_packedRanges.clear();
    m_uploadedBatches.clear();
    m_uploadedThreadCount = 0;
    m_transformsGpu = nullptr;
    m_batchesGpu = nullptr;
    m_threadBatchGpu = nullptr;
    m_surfaceTemplatesGpu = nullptr;
  }
}
