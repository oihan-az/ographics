# Omega Engine

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**A graphics-focused C++ engine for real-time rendering and engine development.**

Omega Engine is built around data-oriented scene systems, modular rendering pipelines and explicit graphics resource management. It provides an integrated runtime for developing real-time rendering techniques, from scene representation and asset acquisition to GPU execution and display output.

## Real-time rendering

The raster rendering pipeline combines independent rendering features that can also be reused in other pipelines, such as offscreen material and mesh previews.

| Technique | Overview |
| :--- | :--- |
| Physically based rendering | Cook–Torrance BRDF, metallic-roughness materials, normal mapping, alpha masking and specular anti-aliasing. |
| Image-based lighting | Diffuse irradiance, prefiltered specular environments and BRDF integration. |
| Atmospheric rendering | Atmosphere-based environment map generation and sky rendering. |
| [Shadow map generation](https://oihan-az.github.io/omega_engine/docs/graphics/render-features/shadow-map-generation.html) | Cascaded directional shadows, point and spot light shadows, atlas-based allocation and configurable shadow filtering. |
| [Volumetric fog](https://oihan-az.github.io/omega_engine/docs/graphics/render-features/volumetric-fog.html) | Froxel-based volumetric lighting, temporal reconstruction, scattering integration and fog composition. |
| HDR and post-processing | Histogram-based automatic exposure, ACES-fitted tone mapping and dithering. |

## Engine systems

Entity and component storage and structural hierarchies are provided by [Omega ECS](../omega_ecs/README.md). Scene membership, prefabs, names and spatial transforms are provided by [Omega Scene](../omega_scene/README.md). Generic component, asset and entity hierarchy serialization is provided by [Omega Serialization](../omega_serialization/README.md).

- **Scene management:** entities, components, hierarchical transforms, cameras, lights and renderables.
- **Graphics assets:** asynchronous mesh and texture streaming, CPU/GPU memory budgets, residency policies and submission-aware resource lifetime.
- **Materials and geometry:** typed materials, native prefabs, textures, mesh primitives and GPU material binding management.
- **Performance instrumentation:** CPU and GPU timings, rendering feature profiling and memory monitoring.

The [graphics asset management system](https://oihan-az.github.io/omega_engine/docs/graphics/systems/graphics-asset-management.html) separates asset identity from CPU and GPU representations, allowing scene rendering and editor tools to acquire resources on demand under a common residency model.

For technical articles, diagrams and interactive explanations of rendering techniques, see the [graphics documentation](https://oihan-az.github.io/omega_engine/docs/graphics/index.html).

## Runtime registration

The demo and Editor select the built-in PBR runtime through `EngineDesc::runtime_modules`. The PBR registration installs its component and material serializers, renderable asset tracking, and the PBR and Unlit pipeline factories. Both built-in pipelines consume the same renderable type.

Applications can provide additional runtime module descriptors before constructing Engine. Modules register their types in descriptor order before any project content is loaded. Pipeline selection uses the registered pipeline IDs.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.

The standalone demo uses procedural geometry by default. To load native assets, pass the project Assets directory and optionally a prefab persistent ID, rather than a source model file.
