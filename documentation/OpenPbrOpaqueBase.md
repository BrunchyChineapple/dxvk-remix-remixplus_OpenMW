# Experimental OpenPBR opaque base

Enable **OpenPBR Opaque Base (Experimental)** under **Opaque Material** in the developer menu, or set
`rtx.opaqueMaterial.enableOpenPbrOpaqueBase = True` in `rtx.conf`.

The mode uses [OpenPBR Surface's glossy-diffuse base](https://academysoftwarefoundation.github.io/OpenPBR/#model/basesubstrate/glossy-diffuse).
It uses the reference EON diffuse lobe with the fast directional albedo fit. Remix's existing GGX specular lobe supplies
an approximation to the directional albedo of the gloss. Both the lighting evaluation and cosine-weighted diffuse
sampler use the same layered evaluation.

Existing material inputs supply the base color, metalness and specular roughness. Perceptual specular roughness also
drives diffuse roughness until the asset path can expose a separate input. The trial uses the existing reflection and
emission paths and covers standard opaque reflection. Water, eyes, hair cards, thin films and subsurface materials
retain their specialized shading. OpenPBR material import, transmission, coat and fuzz are outside this trial.

The EON evaluation is adapted from [the MIT-licensed reference](https://github.com/jamportz/EON-diffuse/tree/3745d9b895316b585451a4ba541a7f3015cdf6bd).
