# ogfx

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**A low-level C++ graphics abstraction for explicit GPU programming.**

ogfx provides an API-agnostic render hardware interface for graphics, compute and hardware ray tracing. It retains explicit control over resource creation, command recording, synchronization and submission without imposing a rendering pipeline or engine architecture.

## Capabilities

- **GPU resources:** buffers, images, samplers, resource sets and descriptor allocation.
- **Graphics and compute:** configurable pipeline state, render passes, indexed and indirect drawing, compute dispatch and inline constants.
- **Synchronization and transfers:** fences, semaphores, resource barriers, image transitions, copies, blits and mipmap generation.
- **Hardware ray tracing:** acceleration structure construction, ray tracing pipelines and ray dispatch.
- **Device and presentation:** feature and queue selection, swapchains and timestamp queries.

The Vulkan backend encapsulates native object lifetime in C++ classes while allowing direct native-handle interoperability where required. Optional GPU capabilities, including hardware ray tracing, are subject to device support.

Unlike a higher-level renderer, ogfx leaves the organization of workloads and synchronization policy to the application, making it suitable for custom rendering engines and general-purpose GPU workloads.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
