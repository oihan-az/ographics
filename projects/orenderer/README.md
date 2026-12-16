# orenderer

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**A composable architecture for building rendering pipelines from independent features.**

orenderer provides the organizational layer between individual GPU workloads and a complete rendering pipeline. Rendering techniques are expressed as independent features, allowing them to be combined, replaced and reused across different rendering contexts.

## Design

- **Modular rendering features:** encapsulate a technique and the GPU workloads it contributes to a pipeline.
- **Pipeline composition:** assemble features into application-defined pipelines, each with its own render graph.
- **Renderer orchestration:** manage multiple pipeline instances, active pipeline selection and shared resources.
- **Execution and profiling:** coordinate compilation, frame execution, swapchain recreation and feature-level GPU timings.

A feature can contribute several GPU passes without exposing their internal scheduling to the rest of the application. This allows the same rendering technique to be used in a scene renderer and an offscreen preview, for example, without maintaining separate implementations.

orenderer defines how rendering techniques are organized and executed; it does not prescribe a shading model or fixed rendering pipeline.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
