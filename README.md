# OGraphics

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)
[![Code Quality](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml/badge.svg)](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml)

*A modular, API-agnostic C++ framework for real-time rendering, general-purpose GPU workloads and engine development.*

## Overview

OGraphics is a collection of reusable graphics and engine libraries that form the foundation of **Omega Engine** and **Omega Editor**.

The framework separates platform integration, GPU resource management, workload scheduling and rendering architecture into distinct layers. Each layer has a clearly defined responsibility and can be used without depending on the higher-level engine or editor.

The project emphasizes explicit resource management, modular rendering pipelines, data-oriented design and extensibility.

## Architecture

```mermaid
flowchart BT
    GFX["ogfx"] --> Platform["oplatform"]
    GFX --> Graph["orendergraph"]
    GFX --> Renderer["orenderer"]
    Graph --> Renderer
    Platform --> Engine["Omega Engine"]
    Renderer --> Engine
    Core["omega_engine_core"] --> Engine
    Engine --> Editor["Omega Editor"]

    classDef library fill:#23262B,stroke:#363B43,color:#E1E4E9
    classDef engine fill:#1B1E22,stroke:#D6A653,color:#D6A653,stroke-width:2px
    classDef editor fill:#D6A653,stroke:#FABD49,color:#141619,stroke-width:2px

    class GFX,Platform,Graph,Renderer,Core library
    class Engine engine
    class Editor editor

    linkStyle default stroke:#D6A653,stroke-width:1.5px
```

Arrows indicate the direction in which functionality is provided, from foundational libraries to higher-level systems. The diagram represents the architectural layers rather than every direct build dependency.

| Library | Responsibility |
| :--- | :--- |
| [`ogfx`](libraries/ogfx) | Render hardware interface for GPU resources, command submission, graphics and compute pipelines, synchronization and hardware ray tracing. |
| [`oplatform`](libraries/oplatform) | Platform abstraction, window management, application events and graphics surface integration. |
| [`orendergraph`](libraries/orendergraph) | Dependency-driven GPU workload scheduling, resource transitions, synchronization and profiling. |
| [`orenderer`](libraries/orenderer) | Modular rendering pipelines and composable rendering features. |
| [`omega_engine_core`](libraries/omega_engine_core) | Data-oriented entity and component systems, hierarchy management, mathematics, events and core engine infrastructure. |

The graphics abstraction separates the public interface from API-specific implementations. Vulkan is the supported graphics backend.

## Omega Engine

[Omega Engine](omega_engine) integrates the foundational libraries into a graphics-focused engine built around modular systems and data-oriented architecture.

- Entity-component systems and hierarchical transformations.
- Camera, model and scene management.
- CPU and GPU asset management, asynchronous loading and GPU uploads.
- Materials and modular rendering pipelines.
- CPU and GPU performance and memory monitoring.

### Rendering

Rendering pipelines are composed of independent rendering features that express their GPU workloads through a dependency-driven render graph.

| Technique | Description |
| :--- | :--- |
| Physically based rendering | Metallic-roughness materials and physically based lighting. |
| Image-based lighting | Irradiance maps, prefiltered environment maps and BRDF integration. |
| Atmospheric rendering | Atmospheric lighting and sky rendering. |
| Shadow mapping | Directional, point and spot light shadows with atlas-based resource management. |
| Volumetric fog | Volume-based lighting and participating media. |
| Automatic exposure | Histogram-based exposure adaptation. |
| Tone mapping | HDR to display-referred color conversion. |

The underlying graphics abstraction and render graph also support hardware ray tracing and acceleration structure construction.

## Omega Editor

[Omega Editor](omega_editor) is a graphical environment for interacting with the engine, inspecting resources and developing rendering systems.

- Scene hierarchy, entity inspection and component editing.
- Viewport navigation and transform gizmos.
- Asset browsing, material editing and resource previews.
- Rendering feature configuration and visualization.
- CPU and GPU performance profiling and memory monitoring.

The editor uses the engine's rendering and resource management infrastructure and provides extensible interfaces for editing components, materials and rendering features.

## Building

### Requirements

The Windows x64 build uses the following toolchain:

- Visual Studio 2022 with the Desktop development with C++ workload.
- CMake 3.25 or newer.
- A Vulkan-compatible graphics driver.
- vcpkg.

Set the `VCPKG_ROOT` environment variable to the location of your vcpkg installation. Dependencies are resolved through the repository's [vcpkg manifest](vcpkg.json), including the shader compiler and Vulkan development libraries.

### Configure and build

From the repository root:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Additional build configurations are available:

```powershell
cmake --build --preset windows-debug
cmake --build --preset windows-relwithdebinfo
```

HLSL shader compilation is integrated into the CMake build and produces SPIR-V for the Vulkan backend.

## Development Standards

The project uses a consistent [C++ coding style](CODE_STYLE.md), enforced through automated formatting and static analysis.

- `clang-format` for source formatting.
- `clang-tidy` for naming conventions and static analysis.
- GitHub Actions for automated code quality checks.

---

Developed by Oihan Abruña.
