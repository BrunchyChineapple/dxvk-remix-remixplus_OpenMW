# Upstream review log

Remix Plus never rebases onto `upstream` (NVIDIAGameWorks/dxvk-remix `main`). Once a month, review the upstream commits since the last-reviewed commit and record the review here. Policy: `AGENTS.md`, Upstream Policy.

How to review:
1. `git fetch upstream`, then `git log <last-reviewed>..upstream/main`.
2. Give every commit one row with a verdict and a one-line reason: **take** (port it), **skip**, or **maybe** (decide later, say what would decide it).
3. Port each take on its own branch, one feature at a time, after the license check. Fill in the port commit when it lands.
4. Add a section per review: the date, the commit range, and the table. End the file with the next last-reviewed commit.

Pass 1 used **idea** for what is now **maybe**, and its takes were cherry-picked with `-x`.

## Pass 1: 2026-10-03, `b474e56b0..324aba8f8` (15 commits)

| Upstream | Date | Subject | Decision | Notes |
| --- | --- | --- | --- | --- |
| `ec8132d67` | 09-21 | Windows on Arm build instructions | skip | ARM |
| `94ec487e2` | 09-22 | RTXIO arm64 binaries | skip | ARM |
| `273376713` | 09-22 | REMIX-5768 camera turns when swapping Remix menus | take → `78a832ca1` | Bridge DirectInput hook; helps D3D9 bridge games, not API hosts. AGENTS.md conflict: kept both. |
| `84acb5227` | 09-22 | REMIX-5178 eyes in virtual instances | take → `697b56c25` | Clean. New debug view 52 (Eye Regions), no clash with fork indices. |
| `2ccdd8212` | 09-22 | Medium test image export fix | skip | Test harness |
| `6da218ee8` | 09-23 | REMIX-5137 fallback light volumetric radiance scale | take → `8526d7618` | Clean, new option with GUI. |
| `c7d3aae50` | 09-29 | Image test metrics as post-warmup averages | skip | Test harness |
| `923c61528` | 09-29 | REMIX-4964 reduced VRAM (RTXDI, FG, PSR) | take → `0b2886492` + `ccace60d0` | Include conflict in `rtx_resources.cpp`. `m_rtxdiReservoirBuffer` is now an `AliasedBuffer`: light BVH binding adapted (`ccace60d0`). With gradients off (RR + no ReSTIR GI) RTXDI uses 2 reservoir pages; light BVH select reads and writes its own pixel in page 0, which is safe. |
| `5229c042a` | 09-29 | DLSS-NR on Windows-on-Arm | skip | ARM |
| `271925bee` | 09-30 | REMIX-4964 dead RR code, GBuffer/decal refactor, NEE cleanup | idea | 391-line `geometry_resolver.slangh` rewrite collides with fork GBuffer work (split stages, decals, PSR). Revisit when the renderer split touches the resolver. |
| `9d98e3283` | 09-30 | arm64ec API shim on WoA | skip | ARM |
| `d65fdf029` | 10-01 | ARM64 / ARM64EC GitHub artifacts | skip | CI |
| `11abe8361` | 10-01 | Output installation in GitHub workflow | skip | CI |
| `e048263db` | 10-02 | Sparse rendering: obsolete options, defaults, composite/RTXDI toggle fixes | idea | Fixes are wanted but it removes options and touches RTXDI temporal/spatial reuse next to the light BVH. Port after an in-game check that sparse rendering is used at all. |
| `324aba8f8` | 10-02 | RTXIO bump for arm64 | skip | ARM |

## Between passes: SHaRC only

The SHaRC work compared upstream's `303c81336` (SHaRC 1.8.3 integration), `90d74fbe1` and `8ce1b446f` with ours and ported them by hand (`bd59552f1` .. `90da7c67f`). The rest of the range was not reviewed.

## Between passes: DLSS Frame Generation preset, 2026-10-26

Ported by hand: the DLFG Lite half of `09808cc70` (its DLSS-NR half was ported earlier), the frame generation labels of `97355c1a1` (the DLSS-NR renames were not taken; the menu keeps its own names), and `c1a891bf8` (pipeline-handle race and command-list recycle order; the duplicate acquire wait was already fixed by `616df3dc2`). The rest of the range was not reviewed.

## Between passes: bridge correctness, 2026-10-29

Ported by hand: `3f75d648b` (bridge query completion, shared heap upload snapshots and allocator, present teardown). It corrects `8bbf141e6`, upstream's copy of our bridge transport work, which we already had in our own form. Not taken: the module bridge read position publish, the `consumeResponse` split and the bridge app tests (see the changelog entry). The rest of the range was not reviewed.

## Material texture transforms, 2026-12-05

Ported the Remix Plus adaptation `2575d5e33` of NVIDIA `c5f0f8e7d` (MIT). The fork retains its mesh winding extension and uses the upstream material transform attributes and extension ID.

## Starting point, 2026-10-15

- `upstream/main` is at `029602f83` (2026-10-15).
- Last reviewed: `324aba8f8` (2026-10-02). `324aba8f8..029602f83` is 51 commits, not yet reviewed, apart from the three SHaRC commits above.

## Pass 2: 2026-10-29, `324aba8f8..0ba9973fd` (51 commits)

Ports land on four branches: fix/20261029-upstream-small-fixes, fix/20261029-upstream-rtxdi-best-light, fix/20261029-upstream-sparse-fixes and fix/20261029-upstream-crash-fixes. feat/20261029-upstream-sparse-autorate changes the sparse rendering rates and waits for a decision.

| Upstream | Date | Subject | Decision | Notes |
| --- | --- | --- | --- | --- |
| `e048263db` | 10-02 | Sparse rendering: obsolete options, defaults, composite/RTXDI toggles | taken earlier | Ported with the composite work (`8818ea230`). |
| `c4165bc3b` | 10-05 | Several improvements, optimizations and fixes | partly taken | The alpha blend 1/rate brightness fix is on fix/20261029-upstream-sparse-fixes. Maybe: the single-launch PSR resolve and the split Integrate NEE variants, which collide with our G-buffer split. |
| `ca4d79cac` | 10-06 | Sparse rendering: compact G-buffer | skip | We compact with our own active pixel list. |
| `d34850313` | 10-06 | Restructure instance identification | skip | The D3D9 v2 frontend has its own draw identity. |
| `303c81336` | 10-07 | SHaRC 1.8.3 integration | taken earlier | Hand port `bd59552f1` .. `90da7c67f`. |
| `4b31eac40` | 10-07 | Credits: Pal Mezei | take | fix/20261029-upstream-small-fixes. |
| `6fe1548b3` | 10-09 | Runtime RtxOption namespaces | maybe | 2k lines in the option system. Decide together with `5ff24bc34`. |
| `5ff24bc34` | 10-09 | Per-GPU graphics preset overrides | maybe | 3k lines. Useful for our presets, but needs `6fe1548b3`. |
| `a45396e36` | 10-09 | RTX Spark Auto defaults | skip | ARM64 hardware. |
| `90d74fbe1` | 10-11 | Cache sampling roughness behind transparent surfaces | taken earlier | `bd59552f1`. |
| `e675d2ef5` | 10-12 | Drag speed after Alt+Tab | take | fix/20261029-upstream-small-fixes. |
| `8ce1b446f` | 10-12 | SHaRC update records by preset | taken earlier | `bd59552f1`. |
| `0618cab63` | 10-12 | RTXDI spatial reuse per-pixel offsets | take | fix/20261029-upstream-rtxdi-best-light. |
| `51fef8423` | 10-12 | HDRemix publishing | skip | Packaging. |
| `e14940d58` | 10-13 | Sparse rendering auto parametrization | take, split | Fixes on fix/20261029-upstream-sparse-fixes; the rate scaling and the sparse-aware alpha search on feat/20261029-upstream-sparse-autorate (user decision). Its edit of RtxdiApplicationBridge.slangh (NVIDIA notice) is redone as a wrapper in rtxdi_application_bridge_ext.slangh. The sky probe option is not taken. |
| `ebf5cb8a8` | 10-13 | Release publishing CI | skip | CI. |
| `9919be380` | 10-13 | Shader optimization pass | partly taken | The alpha blend part with the composite work (`8818ea230`). Maybe: the rest (NRC resolve, integrate indirect, skinning). |
| `8459d80f6` | 10-13 | Comment rules in the style guide | skip | Our AGENTS.md has its own. |
| `a04738df3` | 10-13 | Bridge: x64 server fallback | skip | Only matters for ARM64 installs. |
| `57bba448d` | 10-13 | Bridge: server's Remix API init status | maybe | Helps API hosts through the bridge; check with the bridge rework. |
| `92dd62632` | 10-13 | Move publishing doc | skip | Docs. |
| `a9747db5a` | 10-13 | Nsight capture on arm64ec | skip | ARM. |
| `ab9575cb2` | 10-13 | CreateMesh refactor | skip | Refactor only. |
| `ec3146421` | 10-14 | Minimum driver 616.92 | skip | Would refuse to start on older drivers for no feature we use. |
| `196e02a88` | 10-14 | AGENTS.md refresh | skip | Docs. |
| `b205e8799` | 10-15 | Particle spawn normal normalization | take | fix/20261029-upstream-small-fixes. |
| `415d612ae` | 10-15 | Sky cube helpers moved | skip | Refactor only. |
| `3af4a39b7` | 10-16 | Sparse volumetrics on primary hits off by default | take, decision | Default flip on feat/20261029-upstream-sparse-autorate. |
| `92f79132c` | 10-16 | View distance mode for noise-free primary blend | maybe | A new view distance mode; port when a game asks for it. |
| `09808cc70` | 10-16 | DLSS NR update and DLFG Lite | taken earlier | 10-26. |
| `8d418d455` | 10-16 | arm64 package readme | skip | ARM. |
| `273a023f5` | 10-16 | Per-game SHaRC voxel size | skip | Our SHaRC options differ (`rtx.sharc.*`); set it in a game's config if wanted. |
| `9344b88d0` | 10-21 | Surface material index refactor | skip | Refactor only. |
| `97355c1a1` | 10-21 | DLSS NR / FG preset labels | taken earlier | Frame generation labels only (10-26). |
| `c8a654180` | 10-21 | Secret replacements after merges | take | fix/20261029-upstream-small-fixes. |
| `c5f0f8e7d` | 10-21 | Texture transform attributes in the material API | maybe | Remix API feature; port with an API request. |
| `ff38fdb93` | 10-22 | SHaRC firefly clamp 100 | skip | Our SHaRC clamps with `rtx.sharc.maxDepositRatio` (20); try 100 in a game config before changing the default. |
| `8bbf141e6` | 10-19 | Bridge per-frame IPC cost | have equivalent | Our own bridge rework (A3a sent-state cache, A4 non-blocking queries, the transport changes) covers it; the options and `d3d9_sent_state.h` are already in the trunk. |
| `da9aeaa35` | 10-20 | SetConfigVariable option mutex | take | fix/20261029-upstream-small-fixes, with its credits line. |
| `b6fc4386f` | 10-23 | Packman bootstrap 8.7.0 | skip | Packaging; take when a package needs it. |
| `c1a891bf8` | 10-26 | Pipeline-handle race, command-list recycle | taken earlier | 10-26. |
| `3f75d648b` | 10-23 | Bridge: D3D9 synchronization and bounded upload memory | maybe, high | Correctness fixes for `8bbf141e6` (query completion, upload ownership, present teardown). 2.4k lines over our bridge transport changes; needs a bridge build and 32-bit game tests. Next bridge task. |
| `eada2cb93` | 10-26 | Eye material on view models | maybe | Medium port (instance manager, eye shader); next pass. |
| `c57f4644c` | 10-27 | RTXDI best light fixes, RTXDI pin 639c99f | take | fix/20261029-upstream-rtxdi-best-light. The SDK stays unmodified; the jitter option is not added. |
| `54b144a0b` | 10-12 | HL2RTX startup responsiveness | maybe | Async NGX init and deferred workers; touches startup paths we changed. |
| `da72af6b3` | 10-27 | GPU trace skill | skip | Agent tooling. |
| `8f8ac5771` | 10-27 | HdRemix AOV outputs | skip | HdRemix. |
| `8e2dd3931` | 10-27 | Register count reductions | taken earlier | Bit-identical parts on 10-29; the rest changes images. |
| `ca69e0453` | 10-28 | Eyes under the free camera | take | fix/20261029-upstream-small-fixes. |
| `0384d427d` | 10-28 | Painkiller crash fixes | take | fix/20261029-upstream-crash-fixes, without the bone staging change, which our D3D9 path already covers. |
| `6d1b3eab3` | 10-28 | First-hit decals before cached inline PSR | skip | Builds on upstream's first-hit decal resolve before inline PSR (`geometryResolverResolveDecalBeforePSR`), which our G-buffer does not have. |

Last reviewed: `0ba9973fd`.

## Pass 3 for OpenMW on 2026-12-03

Reviewed NVIDIA runtime `0ba9973fd..88a720f54` against Remix Plus `35a98479f` and the verified OpenMW compatibility adapter. The range contains 90 non-merge commits and 78 merge nodes. The source review retained three small ports. Larger API, shader, packaging, and SDK changes need separate tests.

The source files for the selected ports carry NVIDIA's MIT notices. Those notices stay with the ports. The ports introduce no dependencies.

| Upstream | Date | Subject | Decision | Notes |
| --- | --- | --- | --- | --- |
| `59e78479d` | 10-30 | Fix frozen poses and crowd motion-vector artifacts in skinned meshes | maybe | Compare the pose-sharing path with the fork's skinning and validate a crowd scene first. |
| `d8e06b114` | 10-30 | Merge branch 'private/jingham/binq-pk-pr3-skinning-correctness' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `89257d282` | 10-30 | [REMIX-6230] Incremental bindless buffer-descriptor updates | maybe | Measure descriptor updates with retained OpenMW submissions before changing bindless ownership. |
| `9dd9b9398` | 10-30 | Merge branch 'dev/pmezei/minecraft-incremental-bindless' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `35a52d5ca` | 11-02 | delete the DLSS-RR best-light off override | maybe | Compare RTXDI best-light quality and cost with Ray Reconstruction. |
| `5ee5dc355` | 11-02 | Merge branch 'daqil/best_light_on' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `d22f9608c` | 11-02 | Update RTXDI submodule to latest. WAR for NVBUGS 7020086: a fetch in divergent control flow causes a GPU page fault in the G-buffer ray query kernel. | maybe | Test the RTXDI dependency update against the fork's shader bridge and RTXDI suite. |
| `f9dfbae8c` | 11-02 | [REMIX-6292] Adding Color Inversion PostFx, controlled with rtx.postfx.inversionAmount. | skip | The color-inversion effect is outside the current OpenMW runtime goals. |
| `15e3c1ee3` | 11-02 | Merge branch 'postfx-color-inversion' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f963a4455` | 11-02 | [REMIX-6302] Fix bridge state block capture and forward MultiplyTransform API call to the server | skip | The 32-bit D3D9 bridge is outside the native OpenMW path. |
| `bd5f3c800` | 11-02 | Merge branch 'origin/dev/resolve_issue_with_stateblocks' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `975c30c1d` | 11-03 | Merge branch 'war-7020086' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `766c0cacf` | 11-03 | [GH:190] Community feature request. Use nearest magnification for texture grid thumbnails, to make smaller resolution textures more visible. Maintains linear minification. | maybe | Consider when testing editor texture previews. |
| `8872ebc36` | 11-03 | Merge branch 'community/issue-190' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `82927c101` | 11-03 | [REMIX-5620] Fix decals with PSR and raytraced render targets | maybe | The PSR and render-target fix needs a decal scene against the fork's G-buffer. |
| `559e0a67d` | 11-03 | Merge branch 'xbei/REMIX-5620-train-glass-followup' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `5331681a2` | 10-26 | [REMIX-5554] Support live camera emission and material opacity | maybe | The new camera and material controls need a host use case and API compatibility tests. |
| `fbbb6944e` | 11-03 | Merge branch 'codex/remix-5554-camera-lighting-mr' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f04d7182d` | 11-04 | [REMIX-6377] Use the per-vertex tuple stride for skinning buffers in the Remix API | skip | The fork already uses tuple strides for both API mesh creation paths. |
| `5f3912f5c` | 11-04 | Merge branch 'dev/pmezei/remix-api-skinning-stride' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `634daa831` | 11-04 | [GH:923] Gate private Meson subdirs on meson.build presence. Fixes build failures in some corner cases | maybe | Check private-build discovery when reproducing this packaging issue. |
| `e2850a296` | 11-04 | Merge branch 'community/issue-923' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `8b31054d4` | 10-26 | REMIX-3500: Reproject render-target camera motion onto the screen plane | maybe | Test render-target motion with a dedicated camera or monitor scene. |
| `98ea39bdb` | 11-04 | [GH:671][REMIX-3696] Skip Remix API draws during game capture to fix crash | maybe | Separate D3D9 capture from API capture before changing which draws exports include. |
| `176c575be` | 11-04 | Merge branch 'community/issue-671' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `1541c0fd2` | 10-31 | Fix spurious velocity in particle collisions | maybe | Build a repeatable high-contact particle scene before changing the simulation. |
| `4ea991be3` | 11-04 | [REMIX-6230] Remix API: client-version-sized interface copy, strict 0.x patch rule, bridge value-init and version test | maybe | The official API version scheme needs a separate compatibility review with the OpenMW extension. |
| `a728b9279` | 11-04 | Merge branch 'dev/pmezei/minecraft-remixapi-version-compat' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `d705720a5` | 11-04 | Merge branch 'main' into 'private/codex/fix-particle-collision-velocity' | skip | Manual resolution changes upstream instructions only. |
| `b3cdaca9c` | 11-04 | [REMIX-6335] Never refit a pooled BLAS last built with opacity micromaps | skip | The fork already records OMM use on pooled BLAS builds and rejects those refits. |
| `2a497378a` | 11-04 | Merge branch 'blas-omm-refit-fix' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `768e682de` | 11-05 | Merge branch 'private/codex/fix-particle-collision-velocity' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `8c08c677b` | 11-06 | Merge branch 'codex/remix-3500-rt-camera-motion' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `55a9cf1ce` | 11-06 | [REMIX-5937] Add DLSS-NR image tests and Blackwell goldens | skip | Image-test infrastructure for DLSS Neural Radiance is outside this runtime port. |
| `c4359aba0` | 11-06 | Merge branch 'xbei/dlss_nr_ci_tests' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `d3327ae0c` | 11-06 | [REMIX-5391] CPU performance for point instancer: less reallocations, less GPU uploads | maybe | Benchmark a USD point-instancer scene and check the fork's upload path. |
| `8fe3ecfcd` | 11-06 | Merge branch 'less-cpualloc-and-gpuuploads' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f6d7b2cbe` | 10-10 | bridge: fix volume texture lock pitches and upload | skip | The 32-bit D3D9 bridge is outside the native OpenMW path. |
| `830fb7568` | 11-06 | Merge branch 'community/issue-1110' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `bb2ea8b7c` | 11-06 | Add surface-area particle spawn distribution | maybe | Compare particle spawn density in an authored emitter scene. |
| `738144343` | 11-06 | Merge branch 'codex/particle-surface-distribution' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `10b605850` | 11-06 | [REMIX-5391] Disable execution speed throttling on Bridge server executable, otherwise OS deprioritizes DXVK threads, as it's the game's own exe that has the in-focus window | skip | OpenMW hosts the DLL directly and does not launch the 32-bit bridge server. |
| `d61b0d560` | 11-06 | Merge branch 'bridge-exe-high-qos' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `b1f1618b0` | 11-06 | [REMIX-6413][REMIX-6416] Fix corrupted over-curved eye reflections, dark eye whites and parallax | maybe | Review separately with view-model and eye-material fixtures. |
| `f35b86a49` | 11-06 | Merge branch 'eyefix-parallax' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `6809bb070` | 11-09 | [REMIX-6465] Remix API: accept any 0.x patch, serve 0.6.3 clients | maybe | Review with the separate official API version change in 4ea991be3. |
| `ba8113f8b` | 11-08 | Merge branch 'dev/pmezei/remix-6465-api-patch-forward-compat' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `6c552c53a` | 11-09 | Add per-emitter particle screen-size controls | maybe | A particle authoring control needs a test asset and a documented use case. |
| `43f17823b` | 11-09 | Merge branch 'codex/particle-screen-size' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `a0be2f7c3` | 11-09 | Select mesh and material particle emitters in the viewport | maybe | A particle selection feature needs editor workflow testing. |
| `6ded31978` | 11-09 | Merge branch 'private/codex/select-particle-emitters' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `63845ae64` | 11-09 | Addding documentation guidance to Agents.md | skip | Upstream contributor guidance does not change the runtime. |
| `859b81c46` | 11-09 | Merge branch 'agents3' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `62f5d63a5` | 11-09 | [GH:1096][REMIX-6201] Reject missing or malformed bridge server launch arguments | skip | The bridge launch parser is outside the native OpenMW path. |
| `f7278b9cc` | 11-09 | Merge branch 'community/issue-1096' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `4af259dfa` | 11-09 | [GH:1117] Keep USD capture requests pending and log why they are blocked | maybe | Retest pending requests with OpenMW and the fork's USD capture before porting. |
| `4469fe41c` | 11-09 | Merge branch 'community/issue-1117' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `878b12bc5` | 11-09 | [REMIX-6379][REMIX-5403][REMIX-6378] Water plane simulation and water POM silhouette | maybe | OpenMW water and the fork's water shaders need a separate simulation and silhouette test. |
| `f25b969ce` | 11-09 | Merge branch 'watersim' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `693b787e2` | 11-10 | Make particle drag independent of frame rate | maybe | Compare particle behavior across frame rates and check the fork's time-step handling. |
| `6a97faf59` | 11-10 | Merge branch 'codex/fix-particle-drag-timestep' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `159afc39b` | 11-10 | Fix Toolkit GPU crashes from external frame resource reuse | maybe | Review resource lifetime separately with the Toolkit's external presenter. |
| `3540109bd` | 11-10 | Merge branch 'codex/fix-external-presenter-gpu-crash' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `27d1fdedd` | 11-10 | Keep queued particle emitters attached across instance compaction | maybe | Test instance compaction with a scene that queues and removes emitters. |
| `04b429016` | 11-10 | Merge branch 'codex/fix-particle-emitter-instance-identity' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `07f5c6b37` | 11-10 | [GH:1009][REMIX-5244] Skip unallocated subsurface buffers in G-Buffer screenshots | take | Skip unallocated subsurface targets during debug capture. Port 2a2b28a60. |
| `52cc65ff0` | 11-10 | Merge branch 'community/issue-1009' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `33ef09e0e` | 11-10 | [GH:958][REMIX-4966] Skip DLFG backbuffers while the presenter has no swapchain. Fix up other d3d9 handling of no swapchain. https://github.com/NVIDIAGameWorks/rtx-remix/issues/958 | maybe | Check the fork's swapchain and native presentation paths before porting DLFG teardown. |
| `d9ceb6ff5` | 11-10 | Merge branch 'community/issue-958' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `28ca08bee` | 11-10 | [GH:1112] Bound unordered resolve rays at translucent surfaces | skip | NVIDIA reverted this implementation in 6163b6ca4. |
| `854c385ed` | 11-10 | Merge branch 'xbei/gh-1112-translucent-decal-depth' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `62c1a5452` | 11-11 | [REMIX-6414] USDG integration for faster mesh loading and packaging | maybe | USDG is a separate format and packaging change. Validate existing OpenMW assets and exports first. |
| `507c6f16f` | 11-11 | Merge branch 'dev/usdg' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `a7ae74674` | 11-12 | [REMIX-6335] Use blue noise and diffuse alpha to perform an alpha tested dissolve instead of a transparent blend when using legacy alpha state | maybe | Review with the follow-up alpha changes and compare foliage and translucent materials. |
| `02069ba05` | 11-12 | Merge branch 'alpha-blend-dissolve-pattern-exact' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `b92ba2404` | 11-13 | Add compact RTXDI reservoirs and full-resolution reuse for uniform sparse rendering | maybe | Compare against the fork's separate sparse renderer and RTXDI layout. |
| `f68dc88aa` | 11-13 | Merge branch 'daqil/sparse_reservoir_uniform' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `bca249fcf` | 11-13 | [REMIX-6414] Making usdg converter finalization more robust | maybe | Depends on the separate USDG integration. |
| `42b54bbe2` | 11-13 | Merge branch 'dev/usdg_robustness' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `c1afa7110` | 11-14 | [REMIX-6414] Transferring the descriptors of unmodified assets on updates of embedded USDGs | maybe | Depends on the separate USDG integration. |
| `2b46bed0c` | 11-14 | Merge branch 'dev/usdg_update_improvements' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `6163b6ca4` | 11-16 | Revert previous solution for GH:1112, which tweaked bounds for unordered resolve rays on transparent surfaces. This solution doesn't address the reported problem and also caused a regression in decals when viewed from behind a transparent receiver. https://github.com/NVIDIAGameWorks/rtx-remix/issues/1112 | skip | The reverted implementation is absent from this branch. |
| `324b9c990` | 11-16 | Merge branch 'revert/mr-2580-translucent-resolve' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f04dd6d20` | 11-02 | SHaRC: apply the update roughness clamp to anisotropic roughness | maybe | Compare the fork's SHaRC sampling and clamp implementations first. |
| `9a0817a8b` | 11-02 | SHaRC: remove the duplicate Jitter Sequence Length slider | maybe | Verify that the duplicate control exists in the fork's SHaRC UI. |
| `2fcd29fbc` | 11-13 | SHaRC: set the High preset update record target to 65536 | maybe | The High preset budget needs a quality and performance comparison. |
| `32f5aa4e6` | 11-16 | SHaRC: tidy the roughness clamp comments and update the golden images | maybe | Follow the SHaRC clamp decision and use the fork's image baselines. |
| `ef58374dc` | 11-13 | [REMIX-5884] Describe the visible set to out-of-process consumers | maybe | Consider with a concrete consumer for the visible-set API. |
| `1650e8a65` | 11-16 | Merge branch 'pr/160-sharc-update-roughness-clamp' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `185e29ff5` | 11-16 | Merge branch 'dev/nkendallbar/agentic_remix_instance_description' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `1f949b810` | 11-16 | Add explicit shader compile metric and monitor for timeout | skip | Shader-test timeout instrumentation is outside the runtime port. |
| `afb025228` | 11-16 | Merge branch 'dev/jerrans/REMIX-6479' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `e26315c91` | 11-09 | [GH:798] Keep hand-authored NoSave options when saving an option layer | take | Keep file-authored NoSave values transient when edited at runtime. Port 501a04987. |
| `c1c82be1f` | 11-16 | Merge branch 'community/issue-798' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `d84321535` | 11-16 | [REMIX-6335] Replacing the Albedo Alpha Ramp with 3D Simplex Noise | maybe | Review with the alpha dissolve work and compare OpenMW material output. |
| `e2e7c5b96` | 11-16 | Merge branch 'alpha-blend-dissolve-spatial-noise' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `8fc80e27f` | 11-17 | Apply Color Grading After the Local Tonemapper. Saturation, contrast and color balance are available in the global tonemapper and now they are available on the local one too. | maybe | Compare local tonemapping and verify existing OpenMW color grading. |
| `3c7bd9f48` | 11-17 | Merge branch 'local-tonemap-color-grading' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `cb83759c8` | 11-17 | Merge branch 'pr/162-sharc-duplicate-jitter-slider' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `31ac06f9f` | 11-17 | Merge branch 'sharc-high-preset-update-records' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `22f4acb08` | 11-17 | [REMIX-6480] VRAM Robustness Phase 0 (logging and tracking) | maybe | Compare with the fork's VRAM diagnostics before adding instrumentation. |
| `293fa5da2` | 11-17 | Merge branch 'vramLogging' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `c45f785d4` | 11-17 | [REMIX-6230] Experimental GPU-resident scene for Remix API hosts | maybe | The experimental GPU-resident API scene competes with the fork's retained submission path. |
| `3ec3592eb` | 11-17 | Merge branch 'dev/pmezei/minecraft-gpu-resident-scene' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f99c7ddf3` | 11-18 | [REMIX-6504] Spend less time in critical sections of Bridge and DXVK producer-consumer thread pool. Unblock CS thread by extending to 64 cmd buffers per DXVK queue. | maybe | Profile the shared queue and test lifetime changes separately from bridge locks. |
| `92b33e033` | 11-18 | Merge branch 'dev/stsyrendashi/perf-threading-locks' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `1554d27b9` | 11-18 | Compile error fix | skip | The current x64 toolchain builds MathLib. Revisit with the affected platform. |
| `23fc89ea8` | 11-18 | Merge branch 'dev/jerrans/msvc-fix' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `eefaa9783` | 11-19 | Fix GPU-instanced draw position: merged BLAS no longer writes its transform into the shared mesh geometry | skip | The fork already applies the instance address to copied bucket geometry. |
| `588759d23` | 11-19 | Merge branch 'dev/stsyrendashi/fix-merged-blas-transform' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f7ab46439` | 11-19 | [REMIX-6534] Avoid unnecessary mutex lock on RtxOption reads on the hot draw-path, to reduce per-draw CPU overhead | maybe | Review option concurrency guarantees before changing hot-path locking. |
| `bbc584234` | 11-19 | Merge branch 'dev/stsyrendashi/perf-rtxoption-locks' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `3476e758c` | 11-13 | Add particle birth masks from emitter alpha and luminance | maybe | Particle birth masking needs an authored emitter and coverage of existing effects. |
| `a3d5ced12` | 11-19 | [REMIX-6504] Optimize texture streaming budget lookups and GPU-to-CPU readback | take partly | Port the cached readback allocation in cb8b67db1. Keep the fork's mip scheduling and budget code for this pass. |
| `5a61861c1` | 11-19 | Merge branch 'dev/stsyrendashi/perf-texture-budget' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `884dbe2cc` | 11-20 | Merge branch 'codex/particle-texture-birth-mask' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `01327cae7` | 11-20 | Snapshot particle picking IDs with draw geometry | maybe | Test particle picking with changing draw order first. |
| `fbde127dd` | 11-20 | Diffusion profile SSS on View-model geometry | maybe | Review with the fork's view-model and diffusion-profile paths. |
| `cfdc7480f` | 11-20 | Merge branch 'viewmodel-sss-fix' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `1b1c24bf7` | 11-20 | [REMIX-6191] Fix GPU and CPU crashes caused by VRAM pressure and invalid input | maybe | Split by subsystem and add low-VRAM, device-loss, and asset-load repros. |
| `d454fd081` | 11-20 | Merge branch 'vramFixes' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `34e5d79c7` | 11-23 | Initial population of particle id buffer matching previous draw order | maybe | Review with the other particle picking changes. |
| `6e161d22b` | 11-23 | Set the push constant bank correctly and use the specified clear buffer for invalid ids | maybe | Review with the particle ID buffer fixes. |
| `051bb282b` | 11-22 | Merge branch 'private/ptrottier/fix-analysis-2878' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `da2466675` | 11-23 | [REMIX-6504] Optimize per-frame CPU lookups: D3D9 light conversions, draw call cache lookups, point instancer uploads, default material | maybe | Measure each lookup against the fork's scene and D3D9 frontend caches. |
| `843d2c7ed` | 11-23 | Merge branch 'dev/stsyrendashi/perf-scene-caches' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `953eaf136` | 11-23 | [REMIX-6433] Adding dissolve cutout to alpha blended/transparent rendering | maybe | Review together with the other alpha changes and validate OpenMW cutout assets. |
| `58ac72412` | 11-23 | Merge branch 'alpha-blend-dissolve-replacement-parts' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `f4efb1f25` | 11-24 | REMIX-6456: Fix for precision issues when creating a continuing ray from a surface hit | maybe | Port after comparing the fork's G-buffer, PSR, and continuing-ray shaders. |
| `b84e1e99b` | 11-24 | Merge branch 'dev/jerrans/REMIX-6456' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `ff5937125` | 11-26 | [REMIX-6536] Keep skinned mesh templates in host memory and load to device only when skinning/posing from that mesh template | maybe | Test crowded and offscreen animated meshes with the fork's skinning and allocator. |
| `2341b1cc0` | 11-26 | [REMIX-6407] Add the eye reflectivity option to remove a magic number | maybe | Consider with the eye-material rendering changes. |
| `c63f9dd9e` | 11-26 | Merge branch 'dev/stsyrendashi/eye-base-reflectivity' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `4d26122a0` | 11-29 | [REMIX-6585] Reduce allocated unused VRAM | maybe | Measure host-visible allocation classes before adding an allocator knob. |
| `0f4d2788a` | 11-29 | Merge branch 'dev/jerrans/REMIX-6585' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `0836e6f17` | 11-30 | Build TLAS without ALLOW_UPDATE: uses slightly less VIDMEM, and TLAS has a full build each frame | skip | The fork actually refits TLAS on its opted-in path and needs the update flag there. |
| `0303d0b48` | 11-30 | Merge branch 'dev/stsyrendashi/tlas-no-update' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `763e04c9b` | 11-30 | [REMIX-6460] Correct motion vectors for displaced POM surfaces | maybe | Compare motion vectors with the fork's displaced surface and PSR shaders. |
| `ff3c4e46f` | 11-30 | Merge branch 'dev/jerrans/REMIX-6460' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `a85ca176f` | 12-01 | Force subsurface rays to commit alpha-tested hits | maybe | Review with the alpha and SSS work to validate shadowing and transparency. |
| `45913fcab` | 12-01 | Moved the blue-noise activity test onto createRNG and getNextSampleBlueNoise, so no pixel stays inactive across 64-frame cycles. Made a level-L rate active L/256 of the time, and made a rate of 0 never active. Sized blue-noise storage for the new pass count, and raised the measured distribution bound to 0.004 for the moving read. Added --windowOffset X Y to run_tests.py to move the test app's window. Removed a stale comment claiming the DLSS-RR hit distance aliases m_sharedFlagsDense. Added a rule against redundant AI attribution lines spam to AGENTS.md. | maybe | Review the integrated blue-noise fix at the December tip against the fork's sparse renderer. |
| `bbb852a46` | 12-01 | Simplified comment | skip | Comment-only follow-up to the deferred sparse work. |
| `483d1d65a` | 12-01 | [REMIX-6558] Bake single-bone skinning into static instances, to optimize BLAS GPU work and VRAM | maybe | Validate animated and rigid attachments against the fork's build and refit paths. |
| `1cbc1cdfd` | 12-01 | Merge branch 'perf-blas-geometry2' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `e4f79974b` | 12-02 | Add Copilot code review instructions pointing to AGENTS.md and the style guides | skip | Upstream review instructions do not change the runtime. |
| `ba98a58d3` | 12-01 | [REMIX-6350] Adding a GPU shader perf regression CI test and n1x hardware tests. | skip | GPU shader performance CI needs its own setup and hardware baselines. |
| `efd753b8c` | 12-01 | Merge branch 'gpuPerfTest' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `092a0d8a4` | 12-01 | Merge branch 'sss-dissolve-force-opaque' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `94a49b713` | 12-01 | Merge branch 'dev/pmezei/copilot-instructions' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `1a36acc7c` | 12-01 | Moved the blue-noise activity test onto createRNG and getNextSampleBlueNoise, so no pixel stays inactive across 64-frame cycles. Made a level-L rate active L/256 of the time, and made a rate of 0 never active. Sized blue-noise storage for the new pass count, and raised the measured distribution bound to 0.004 for the moving read. Added --windowOffset X Y to run_tests.py to move the test app's window. Removed a stale comment claiming the DLSS-RR hit distance aliases m_sharedFlagsDense. Added a rule against redundant AI attribution lines spam to AGENTS.md. | maybe | Parallel revision of the sparse activity work. Review the December tip. |
| `90f959f63` | 12-01 | Simplified comment | skip | Comment-only follow-up to the deferred sparse work. |
| `3ac1059c8` | 12-02 | Updated comments | skip | Comment-only follow-up to the deferred sparse work. |
| `f4225d6d8` | 12-02 | Merge | skip | Manual resolution changes upstream instructions only. |
| `f62f3f933` | 12-02 | Removed WHITE_NOISE_OVERRIDE support | maybe | Review the white-noise option removal with the integrated sparse activity fix. |
| `e7cff6e2e` | 12-02 | Addressed feedback | maybe | Part of the deferred sparse activity change. |
| `6c7d7948e` | 12-02 | Bumping RTXIO to 39557084 | maybe | Validate the newer RTXIO package with an isolated RTXIO-on run. The established A/B uses RTXIO off. |
| `1f38510dd` | 12-02 | Merge branch 'dev/rtxio_39557084' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `90ede8a5c` | 12-02 | [REMIX-6474] Dim the sky behind particles, except additive layers | maybe | Compare the fork's NUMOS foreground composition with additive and alpha particles. |
| `39bf13bf8` | 12-02 | Merge branch 'dev/pmezei/remix-6474' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `65c7ce3ed` | 12-01 | Moved the blue-noise activity test onto createRNG and getNextSampleBlueNoise, so no pixel stays inactive across 64-frame cycles. Made a level-L rate active L/256 of the time, and made a rate of 0 never active. Sized blue-noise storage for the new pass count, and raised the measured distribution bound to 0.004 for the moving read. Added --windowOffset X Y to run_tests.py to move the test app's window. Removed a stale comment claiming the DLSS-RR hit distance aliases m_sharedFlagsDense. Added a rule against redundant AI attribution lines spam to AGENTS.md. | maybe | Parallel revision of the sparse activity work. Review the December tip. |
| `ebd9968b0` | 12-01 | Simplified comment | skip | Comment-only follow-up to the deferred sparse work. |
| `e286d5a03` | 12-02 | Updated comments | skip | Comment-only follow-up to the deferred sparse work. |
| `b7982913c` | 12-02 | Removed WHITE_NOISE_OVERRIDE support | maybe | Review the white-noise option removal with the integrated sparse activity fix. |
| `9a4ee406b` | 12-02 | Addressed feedback | maybe | Part of the deferred sparse activity change. |
| `0a03f2559` | 12-02 | Merge | skip | Merge node. Review the source changes in their own rows. |
| `ed6755759` | 12-02 | [REMIX-6604] Free instance, surface, TLAS buffers on clear and they will be reallocated on demand | maybe | Test scene-clear resource lifetimes against the fork's retained buffers and previous TLAS. |
| `cf0d7bf9c` | 12-02 | Merge branch 'dev/jerrans/REMIX-6604' into 'main' | skip | Merge node. Review the source changes in their own rows. |
| `88a720f54` | 12-03 | Fixed sparse rendering's blue-noise activity sampling + few infra changes. | maybe | The upstream sparse fix needs image comparisons against the fork's activity masks and compaction. |

Last reviewed: `88a720f54`.

### OpenMW verification

Release runtime through `cb8b67db1` built and ran with OpenMW `31b3d8f37b`. Both moons were visible in the same frame over Balmora. The runtime applied the clear, foggy, rainstorm, and clear presets in order. Debug capture wrote the G-buffer images and skipped the two unallocated subsurface buffers. The settings regression and three other focused suites passed.

Two clear-weather samples averaged 26.72 ms per engine frame with the candidate and 26.93 to 26.98 ms with the previous runtime. The first baseline attempt stopped during fog and wrote a freeze dump. The baseline retry completed the weather sequence.

The test launcher, full results, and captures are in the local `_Comp64NvidiaTest` directory. The original working setup stayed in its separate worktrees.
