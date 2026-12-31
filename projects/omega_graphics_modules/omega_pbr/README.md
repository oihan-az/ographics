# Omega PBR Pipeline

The runtime composes the frame, connects render graph resources and forwards camera changes. Each module owns its implementation and shader sources. The pipeline delegates settings conversion to the corresponding module.

| Module | Responsibility |
| --- | --- |
| [Lights](../omega_lights/runtime/README.md) | Light components, serialization and GPU light data |
| [Shadows](../omega_shadows/runtime/README.md) | Shadow casters, atlas allocation, visibility and filtering |
| [Atmosphere](../omega_atmosphere/runtime/README.md) | Per-frame sky rendering and cached lighting cubemap generation |
| [IBL](../omega_ibl/runtime/README.md) | Irradiance, environment prefiltering and BRDF integration |
| [PBR Surfaces](../omega_pbr_surface/runtime/README.md) | Surface shading, render items, material authoring and import |
| [Volumetric Fog](../omega_volumetric_fog/runtime/README.md) | Froxel lighting, reconstruction and composition |
| [Tone Mapping](../omega_tone_mapping/runtime/README.md) | Exposure, highlight compression and sRGB encoding |
| [Dithering](../omega_dithering/runtime/README.md) | Interleaved gradient noise and conversion to RGBA8 UNORM |
| [Opaque Material](../omega_opaque_material/runtime/README.md) | Base color, alpha masking, material assets and editor tools |

## Real-time rendering

The PBR editor plugin owns the offscreen pipeline and providers for material, mesh and prefab previews. It bakes the atmospheric environment and IBL maps once during startup. The preview uses a fixed exposure of 0.8 and a directional light intensity of 2.25. Diffuse and specular IBL multipliers of 8/3 and 8 compensate for the dimmer light driving the atmosphere. This makes sky reflections easier to see on glossy white surfaces. The regular tone mapper applies ACES and sRGB encoding after shading and preserves alpha. Scene exposure settings remain independent.

| Technique | Overview |
| :--- | :--- |
| Physically based rendering | Cook–Torrance BRDF, metallic-roughness materials, normal mapping, alpha masking and specular anti-aliasing. |
| Image-based lighting | Diffuse irradiance, prefiltered specular environments and BRDF integration. |
| Atmospheric rendering | A compute pass integrates scattering from the camera each frame at pixels where depth remains at its clear value. IBL uses a separate capture at the world origin with the configured ground offset. Changes to the selected sun or atmosphere refresh that capture. |
| [Shadow map generation](https://oihan-az.github.io/ographics/graphics/render-features/shadow-map-generation.html) | Cascaded directional shadows, point and spot light shadows, atlas-based allocation and configurable shadow filtering. |
| [Volumetric fog](https://oihan-az.github.io/ographics/graphics/render-features/volumetric-fog.html) | Froxel-based volumetric lighting, temporal reconstruction, scattering integration and fog composition. |
| Tone mapping | Histogram-based automatic exposure and ACES-fitted tone mapping. |
| Dithering | Reduces banding when storing the display image at 8 bits per channel. |

## Editor integration

The PBR editor directory includes the seven feature companions for existing workspace builds. Each builds a separate plugin with its original factory and ID. The pipeline plugin supplies scene templates and selects the required plugins. Its ID is omega.pbr_pipeline.

See [runtime integration](runtime/README.md) and [editor discovery](../../omega_editor/README.md).
