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
between the interface and the diffuse substrate. The options are profile-wide. Water, eyes, hair cards, thin films and
subsurface materials retain their specialized shading. Native OpenPBR material import, transmission, coat and fuzz
require further integration.

The EON evaluation is adapted from [the MIT-licensed reference](https://github.com/jamportz/EON-diffuse/tree/3745d9b895316b585451a4ba541a7f3015cdf6bd).
