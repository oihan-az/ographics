# Omega Engine Core

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**Data-oriented foundations for C++ engine development.**

Omega Engine Core provides the fundamental data structures and runtime systems for representing and updating engine state. Its focus is reusable infrastructure independent of scene representation, a window or renderer.

## Core systems

- **Containers:** generic sparse sets and handle utilities.
- **Event processing:** typed, double-buffered event queues for communication across update boundaries.
- **Mathematics:** vectors, matrices, quaternions, transformations and projection utilities.
- **Runtime infrastructure:** range allocation, asynchronous loading and task execution, CPU timing and process memory monitoring.

Entity and component management is provided separately by [Omega ECS](../omega_ecs/README.md), which builds on these generic primitives.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
