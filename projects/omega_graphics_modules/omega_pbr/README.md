# Omega PBR Pipeline

The runtime composes the frame, connects render graph resources and forwards camera changes. Each module owns its implementation and shader sources. The pipeline delegates settings conversion to the corresponding module.

| Module | Responsibility |
| --- | --- |
| [Lights](../omega_lights/runtime/README.md) | Light components, serialization and GPU light data |
| [Shadows](../omega_shadows/runtime/README.md) | Shadow casters, atlas allocation, visibility and filtering |
| [Atmosphere](../omega_atmosphere/runtime/README.md) | Observer selection and environment generation |
| [IBL](../omega_ibl/runtime/README.md) | Irradiance, environment prefiltering and BRDF integration |
| [PBR Surfaces](../omega_pbr_surface/runtime/README.md) | Surface shading, render items, material authoring, import and previews |
| [Skybox](../omega_skybox/runtime/README.md) | Background from a supplied cubemap |
| [Volumetric Fog](../omega_volumetric_fog/runtime/README.md) | Froxel lighting, reconstruction and composition |
| [Tone Mapping](../omega_tone_mapping/runtime/README.md) | Exposure, highlight compression and sRGB encoding |
| [Dithering](../omega_dithering/runtime/README.md) | Interleaved gradient noise and conversion to RGBA8 UNORM |
| [Opaque Material](../omega_opaque_material/runtime/README.md) | Base color, alpha masking, material assets and editor tools |

## Real-time rendering

The PBR raster pipeline combines rendering features that also support offscreen material and mesh previews.

| Technique | Overview |
| :--- | :--- |
| Physically based rendering | Cook–Torrance BRDF, metallic-roughness materials, normal mapping, alpha masking and specular anti-aliasing. |
| Image-based lighting | Diffuse irradiance, prefiltered specular environments and BRDF integration. |
| Atmospheric rendering | Atmosphere-based environment map generation and sky rendering. |
| [Shadow map generation](https://oihan-az.github.io/ographics/graphics/render-features/shadow-map-generation.html) | Cascaded directional shadows, point and spot light shadows, atlas-based allocation and configurable shadow filtering. |
| [Volumetric fog](https://oihan-az.github.io/ographics/graphics/render-features/volumetric-fog.html) | Froxel-based volumetric lighting, temporal reconstruction, scattering integration and fog composition. |
| Tone mapping | Histogram-based automatic exposure and ACES-fitted tone mapping. |
| Dithering | Reduces banding when storing the display image at 8 bits per channel. |

## Editor integration

The PBR editor directory includes the seven feature companions for existing workspace builds. Each builds a separate plugin with its original factory and ID. Skybox is a runtime pass. The pipeline plugin supplies scene templates and selects the required plugins. Its ID is omega.pbr_pipeline.

See [runtime integration](runtime/README.md) and [editor discovery](../../omega_editor/README.md).
