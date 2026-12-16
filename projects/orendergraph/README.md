# orendergraph

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**A dependency-driven render graph for graphics and general-purpose GPU workloads.**

orendergraph lets rendering code describe GPU operations in terms of nodes and the resources they access, rather than manually organizing the complete sequence of passes and barriers. It derives execution dependencies, orders workloads and manages the resource-state transitions between them.

## Capabilities

- **Graph scheduling:** automatic dependency analysis from declared resource reads and writes, explicit ordering constraints and cycle detection.
- **GPU workloads:** rasterization, compute, image blits, ray tracing and BLAS/TLAS construction.
- **Resource management:** typed handles, imported resources, resource pools and graphics object reuse.
- **Execution control:** per-frame and one-time operations, with support for frame-boundary resource transitions.
- **Instrumentation:** GPU timestamp measurements for individual graph nodes.

The graph records workloads into a command buffer while the application retains control of submission. This keeps individual passes focused on their GPU work and provides a common execution model for both recurring rendering operations and initialization workloads.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
