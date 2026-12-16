# Omega Engine Core

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**Data-oriented foundations for C++ engine development.**

Omega Engine Core provides the fundamental data structures and runtime systems for representing and updating engine state. Its focus is efficient entity-based data access and predictable coordination between systems, independent of a window or renderer.

## Core systems

- **Entity and component management:** typed component storage built on sparse sets, dense data access and deferred structural changes.
- **Entity hierarchy:** parent-child relationships, cycle prevention and reparenting semantics.
- **Event processing:** typed, double-buffered event queues for communication across update boundaries.
- **Mathematics:** vectors, matrices, quaternions, transformations and projection utilities.
- **Runtime infrastructure:** range allocation, asynchronous loading and task execution, CPU timing and process memory monitoring.

Entity identity, component storage, hierarchical relationships and event delivery are kept separate so that higher-level systems can operate on shared scene data without owning its representation or lifetime.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
