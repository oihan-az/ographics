# Omega Engine

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**A graphics-focused C++ engine for real-time rendering and engine development.**

Omega Engine is built around data-oriented scene systems, modular rendering pipelines and explicit graphics resource management. It provides an integrated runtime for developing real-time rendering techniques, from scene representation and asset acquisition to GPU execution and display output.

Concrete rendering techniques are provided by graphics modules such as [Omega PBR](../omega_graphics_modules/omega_pbr/README.md). [Omega Graphics](graphics/README.md) provides the scene pipeline interface, camera system, graphics assets, and renderable and material contracts.

## Engine systems

Entity and component storage and structural hierarchies are provided by [Omega ECS](ecs/README.md). Scene membership, prefabs, names and spatial transforms are provided by [Omega Scene](scene/README.md). Generic component, asset and entity hierarchy serialization is provided by [Omega Serialization](serialization/README.md).

- **Scene management:** entities, components, hierarchical transforms and cameras.
- **Graphics assets:** asynchronous mesh and texture streaming, CPU/GPU memory budgets, residency policies and submission-aware resource lifetime.
- **Materials and geometry:** typed materials, native prefabs, textures, mesh primitives and GPU material binding management.
- **Performance instrumentation:** CPU and GPU timings, rendering feature profiling and memory monitoring.

The [graphics asset management system](https://oihan-az.github.io/omega_engine/docs/graphics/systems/graphics-asset-management.html) separates asset identity from CPU and GPU representations, allowing scene rendering and editor tools to acquire resources on demand under a common residency model.

For technical articles, diagrams and interactive explanations of rendering techniques, see the [graphics documentation](https://oihan-az.github.io/omega_engine/docs/graphics/index.html).

## Runtime registration

Applications can provide runtime module descriptors through `EngineDesc::runtime_modules`. The engine registers them in descriptor order before project content loads. Pipeline selection uses the registered pipeline IDs.

The standalone engine demo links Omega PBR explicitly. [Omega Editor](../omega_editor/README.md) discovers its plugin packages at startup and registers the modules selected by the project's `.omega` file before loading assets and scenes. Unlit and Wireframe are Editor viewport modes.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.

The standalone demo uses procedural geometry by default. To load native assets, pass the project Assets directory and optionally a prefab persistent ID, rather than a source model file.
