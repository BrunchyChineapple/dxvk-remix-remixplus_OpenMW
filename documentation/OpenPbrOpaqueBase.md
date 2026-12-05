# Experimental OpenPBR opaque base

Enable **OpenPBR Opaque Base (Experimental)** under **Opaque Material** in the developer menu, or set
`rtx.opaqueMaterial.enableOpenPbrOpaqueBase = True` in `rtx.conf`.

The mode uses [OpenPBR Surface's glossy-diffuse base](https://academysoftwarefoundation.github.io/OpenPBR/#model/basesubstrate/glossy-diffuse).
It uses the reference EON diffuse lobe with the fast directional albedo fit. Remix's existing GGX specular lobe supplies
an approximation to the directional albedo of the gloss. Both the lighting evaluation and cosine-weighted diffuse
sampler use the same layered evaluation.

Existing material inputs supply the base color, metalness and specular roughness. The opaque developer controls
also provide the following options while the base mode is on.

| Option under `rtx.opaqueMaterial` | Default | Effect |
| --- | --- | --- |
| `enableOpenPbrLayeredDiffuse` | `False` | Apply the gloss layer's directional transmission on entry and exit. The diffuse BRDF is reciprocal for a fixed surface interaction. |
| `openPbrDiffuseRoughness` | `-1.0` | Inherit perceptual specular roughness at a negative value. Values from 0 to 1 set the EON diffuse roughness independently. |
| `openPbrSpecularIor` | `1.5` | Set the dielectric F0 of ordinary replacement materials from an IOR between 1 and 3. Fully metallic texels retain their authored reflectivity. |

Both directional transmission terms use Remix's fitted GGX albedo. The model conservatively omits internal bounces
between the interface and the diffuse substrate. These options provide profile defaults. Water, eyes, hair cards and legacy thin-film and subsurface materials retain their specialized shading.

### Per-material controls on opaque replacements

When the OpenPBR opaque base is enabled, author the following float inputs on a Remix opaque USD shader.
Use the names without the OpenPBR prefix on a native MaterialX OpenPBR Surface node.

| Remix USD input | MaterialX input | Behavior when authored |
| --- | --- | --- |
| inputs:openpbr_specular_ior | inputs:specular_ior | Use this dielectric IOR, from 1 to 3. The conductor's color comes from the metal's base color. |
| inputs:openpbr_specular_weight | inputs:specular_weight | Scale dielectric normal-incidence reflectance before evaluating the opaque Fresnel approximation. Scale the conductor's whole Fresnel lobe with a weight from 0 to 1. |
| inputs:openpbr_base_diffuse_roughness | inputs:base_diffuse_roughness | Set the EON diffuse roughness from 0 to 1 independently of the specular highlight. |

The profile supplies defaults for IOR and diffuse roughness. Missing specular weight uses unit weight.
A weight of zero removes the base specular lobe. This pass covers opaque replacements, including metallic texels.

The EON evaluation is adapted from [the MIT-licensed reference](https://github.com/jamportz/EON-diffuse/tree/3745d9b895316b585451a4ba541a7f3015cdf6bd).

### Opaque anisotropy, thin film and subsurface

Author float `inputs:openpbr_specular_roughness_anisotropy` from 0 to 1 to stretch the opaque GGX distribution.
The OpenPBR roughness mapping uses the existing Remix shading frame.

Author float `inputs:openpbr_thin_film_weight` from 0 to 1 to mix coated and uncoated Fresnel.
Float `inputs:openpbr_thin_film_thickness` is in micrometers and defaults to 0.5. The existing Fresnel
kernel supports thicknesses up to 1.5 micrometers. Float `inputs:openpbr_thin_film_ior` defaults to 1.4
and supports 1 to 3. An Airy interference calculation estimates substrate IOR from each RGB channel’s reflectivity.

Author float `inputs:openpbr_subsurface_weight` from 0 to 1 to blend diffuse and diffusion-profile direct lighting.
Use color3f `inputs:openpbr_subsurface_color`, float `inputs:openpbr_subsurface_radius` in centimeters,
color3f `inputs:openpbr_subsurface_radius_scale` for relative RGB radii, and float
`inputs:openpbr_subsurface_scatter_anisotropy` for the existing diffusion profile parameters.
Indirect scattering keeps the renderer’s current diffusion approximation.

### Coat and fuzz on opaque replacements

On the replacement's existing Remix opaque USD shader, author any of these float inputs. Enable the OpenPBR opaque
base in the profile to use the layers.

| USD input | Default | Range |
| --- | --- | --- |
| inputs:openpbr_coat_weight | 0 | 0 to 1 |
| inputs:openpbr_coat_roughness | 0 | 0 to 1 |
| inputs:openpbr_fuzz_weight | 0 | 0 to 1 |
| inputs:openpbr_fuzz_roughness | 0.5 | 0 to 1 |

For example, use a coat weight of 0.5 and coat roughness of 0.25 on finished wood. For fabric, use a fuzz weight
of 0.45 and fuzz roughness of 0.6. Existing maps provide the base material, and the layers share its normal.
The coat uses an isotropic GGX reflection with a dielectric IOR of 1.6. Fuzz uses Adobe's volumetric sheen
LTC table. The renderer attenuates the underlying lobes and uses a mixture of the base, coat and fuzz PDFs for
specular sampling. Coat and fuzz both use neutral color in this preview.

Native OpenPBR material graphs, coat tint and a separate coat normal need further integration.

### Absorbing transmission

On an opaque or translucent Remix replacement shader, set `inputs:openpbr_transmission_weight` between 0
and 1. Weight 0 leaves the existing material selection in place. Weight 1 selects the transmitting dielectric.
Intermediate weights blend a glossy-diffuse dielectric substrate with the transmitting substrate under one
shared specular interface. Rays that enter solid glass apply the transmission weight once and keep their
volume absorption and scattering until they exit.

For intermediate weights, `inputs:openpbr_base_color` supplies linear RGB, `inputs:openpbr_base_weight`
scales the diffuse color, and `inputs:openpbr_base_diffuse_roughness` controls the diffuse lobe. Existing
Remix diffuse color and texture inputs also supply the substrate. USD MaterialX nodes use the equivalent
unprefixed inputs. Partial transmission adds diffuse reflection and primary direct lighting. The
glossy-diffuse substrate uses the EON approximation and shares the glass normal.

Set `inputs:base_metalness` on a MaterialX OpenPBR node to mix a conductor with the dielectric base.
Remix replacement shaders accept `inputs:openpbr_base_metalness` and fall back to their existing
metallic constant and texture. A direct MaterialX float image can supply per-texel metalness.
The metallic share reflects using the base color and GGX. The dielectric share transmits and reflects
according to its IOR, transmission weight and bulk properties. At metalness 1 the material is fully
metallic. A ray that enters glass keeps its medium through the exit. Coat and fuzz sit above the mixture.

| USD input | Default | Meaning |
| --- | --- | --- |
| inputs:openpbr_transmission_color | (1, 1, 1) | Linear RGB transmission color. |
| inputs:openpbr_transmission_depth | 0 | Length in centimeters for the transmission color of a closed volume. Remix converts it using the scene scale. |
| inputs:openpbr_transmission_scatter | (0, 0, 0) | RGB scattering per reference depth through a closed medium. |
| inputs:openpbr_transmission_scatter_anisotropy | 0 | Phase anisotropy, clamped to -0.99 to 0.99. Positive values favor forward scattering. |
| inputs:openpbr_specular_roughness_anisotropy | 0 | Directional GGX stretch from 0 to 1 for rough glass. |
| inputs:openpbr_specular_roughness | 0 | Perceptual roughness from 0 to 1. |
| inputs:openpbr_specular_ior | 1.5 | Dielectric index of refraction, clamped to the supported range of 1 to 3. |
| inputs:openpbr_geometry_thin_walled | false | Treat a pane as a thin sheet and use its color at normal incidence. |
| inputs:openpbr_transmission_dispersion_scale | 0 | Wavelength-dependent refraction in solid glass, scaled from 0 to 1. |
| inputs:openpbr_transmission_dispersion_abbe_number | 20 | Abbe number at full dispersion scale. The minimum accepted value is 9. |

Closed volumes with positive depth use Beer–Lambert absorption. Zero depth tints each refraction event and
leaves the interior clear. Thin sheets use angle-dependent absorption across two dielectric interfaces.
They also transmit colored light in the thin-surface visibility pass.

A positive roughness on solid glass uses the same GGX distribution for reflection and refraction.
The material samples a visible facet before evaluating dielectric Fresnel, so total internal reflection
follows the sampled facet. Smooth sheets preserve the net ray direction. A positive sheet roughness approximates
directional spread with a mirrored GGX lobe and an IOR-dependent width, using the two-interface series at the
macroscopic incidence angle. Sheet transmission leaves the current volume unchanged.

For cloudy glass, use solid geometry, a positive transmission depth, and a positive RGB scattering value.
Volume scattering samples collisions inside the glass and uses a Henyey–Greenstein phase function.
The reference depth scales both extinction and scattering. The renderer applies the OpenPBR gray offset
when calculating absorption would otherwise give a negative channel. Surface roughness only controls
the dielectric interface. A zero transmission depth uses interface tint on solid glass. Thin sheets use
their authored transmission color at normal incidence.

Volume collisions share the path tracer’s indirect bounce budget. This implementation samples the phase
function to find light through subsequent path segments. It has no separate volume light sampling or caustic
solver. The medium state represents one closed volume at a time.

Solid glass with dispersion uses an RGB approximation to Cauchy's equation. The integrator samples
one channel at the first dispersive interface, carries it through subsequent interfaces and reweights
the path once. The effect is resolved by the stochastic path instead of primary surface replacement.
The opaque coat and fuzz controls also apply to glass. The integrator samples both reflection layers
and scales substrate throughput by the amount that passes through each layer traversal. The coat
uses the default IOR and both layers share the glass shading normal. Glass layers use the indirect
path tracer and a directional attenuation approximation.

A closed volume can mix its subsurface diffusion profile and glass. For a nonmetallic material at
transmission weight 0.4 and subsurface weight 0.75, the substrate is 40% glass, 45% subsurface
scattering and 15% glossy diffuse, beneath the shared dielectric reflection. Use the same
subsurface color, radius, radius scale and anisotropy as on the opaque material.
Direct lighting evaluates the diffusion profile at surface points. Indirect bounces use the
profile color in a local diffuse approximation. The mix uses the subsurface diffusion-profile setting.

For a thin-walled material, subsurface color scatters diffusely on both sides of the sheet. The
subsurface anisotropy splits that color between the two hemispheres. Zero splits it evenly and
positive values favor transmission. The same diffuse roughness applies on both sides. The
glass share retains its specular transmission and the sheet never opens a volume. Subsurface
radius and radius scale apply only to closed materials. Straight shadow rays use the glass share.

### USD OpenPBR Surface nodes

A USD material can connect its MaterialX or universal surface output to a shader with
`info:id = "ND_open_pbr_surface_surfaceshader"`. The runtime reads authored constant values using
MaterialX input names, such as `inputs:base_color` and `inputs:transmission_weight`. Interpret
base color as linear RGB. A material with a Remix MDL surface output keeps its existing import path.

This path reads base weight, color, metalness and specular roughness, along with the coat, fuzz,
anisotropy, thin film, and subsurface and transmission parameters described above. The opaque base
accepts the authored IOR, specular weight and diffuse roughness controls listed above. Base color, metalness and opaque specular roughness
can also connect directly to MaterialX image nodes using the mesh's default texture coordinates.
Standalone MaterialX documents, custom coordinate graphs and other connections require graph support.
