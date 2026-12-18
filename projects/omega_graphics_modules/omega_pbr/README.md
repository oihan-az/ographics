# Omega PBR

Omega PBR supplies the physically based scene pipeline for Omega Graphics. Its runtime and Editor tooling live together so both can evolve with the rendering features they support.

| Part | Target | Role |
| --- | --- | --- |
| [Runtime](runtime/README.md) | `omega_pbr` | Scene pipeline, materials, renderables, lights, shaders, and serializers |
| Editor companion | `omega_pbr_editor` | Component and material editors, model import adapters, previews, scene templates, and diagnostics |
| Editor plugin package | `omega_pbr_plugin` | Combines the runtime and companion behind the versioned Editor plugin entry point |

## Real-time rendering

The PBR raster pipeline combines rendering features that also support offscreen material and mesh previews.

| Technique | Overview |
| :--- | :--- |
| Physically based rendering | Cook–Torrance BRDF, metallic-roughness materials, normal mapping, alpha masking and specular anti-aliasing. |
| Image-based lighting | Diffuse irradiance, prefiltered specular environments and BRDF integration. |
| Atmospheric rendering | Atmosphere-based environment map generation and sky rendering. |
| [Shadow map generation](https://oihan-az.github.io/omega_engine/docs/graphics/render-features/shadow-map-generation.html) | Cascaded directional shadows, point and spot light shadows, atlas-based allocation and configurable shadow filtering. |
| [Volumetric fog](https://oihan-az.github.io/omega_engine/docs/graphics/render-features/volumetric-fog.html) | Froxel-based volumetric lighting, temporal reconstruction, scattering integration and fog composition. |
| HDR and post-processing | Histogram-based automatic exposure, ACES-fitted tone mapping and dithering. |

## Using PBR in Omega Editor

The workspace build stages the plugin manifest and binary in `modules/omega_pbr_plugin/` beside the Editor executable and stages the shader files in `shaders/`. Once discovered, the plugin contributes the Basic Scene and Sponza templates to the launcher. Each project controls whether `omega.pbr` is active and whether `pbr` is its default game pipeline.

For module discovery and project settings, see the [Omega Editor README](../../omega_editor/README.md).
