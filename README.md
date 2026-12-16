# OGraphics

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)
![Development](https://img.shields.io/badge/Status-In_Development-D6A653?style=flat-square&labelColor=141619)
[![Code Quality](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml/badge.svg)](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml)

*A modular C++ framework for real-time rendering, graphics programming and engine development.*

---

## Overview

OGraphics is a collection of graphics and engine-development libraries built with the goal of creating **Omega Engine**, a game and graphics engine developed from the ground up.

The project focuses on building independent, reusable libraries that provide clearly defined layers of functionality, ranging from low-level GPU resource management to higher-level rendering systems and engine architecture.

Rather than developing the engine as a single monolithic application, OGraphics establishes a modular foundation on which increasingly complex systems can be built.

The ultimate goal is to create a flexible environment for exploring modern graphics techniques, rendering architectures and real-time engine development.

## Architecture

OGraphics follows a layered architecture in which higher-level systems build upon lower-level libraries.

```mermaid
flowchart BT
    Platform["oplatform"]
    RHI["ogfx"]
    RG["orendergraph"]
    Renderer["orenderer"]
    Core["omega_engine_core"]
    Engine["Omega Engine"]
    Editor["Omega Editor"]

    RHI --> Platform
    RHI --> RG
    RHI --> Renderer
    RG --> Renderer

    Platform --> Engine
    Renderer --> Engine
    Core --> Engine

    Engine --> Editor

    classDef library fill:#23262B,stroke:#363B43,color:#E1E4E9
    classDef engine fill:#1B1E22,stroke:#D6A653,color:#D6A653,stroke-width:2px
    classDef editor fill:#D6A653,stroke:#FABD49,color:#141619,stroke-width:2px

    class Platform,RHI,RG,Renderer,Core library
    class Engine engine
    class Editor editor

    linkStyle default stroke:#D6A653,stroke-width:1.5px
```

Arrows represent the direction in which functionality is provided, from lower-level libraries to higher-level systems. The diagram highlights the primary architectural relationships rather than every direct build dependency.

### Libraries

| Library | Responsibility |
| :--- | :--- |
| [`oplatform`](libraries/oplatform) | Platform abstraction, window management and application events |
| [`ogfx`](libraries/ogfx) | Render Hardware Interface and GPU resource management |
| [`orendergraph`](libraries/orendergraph) | Dependency-driven render graph, resource transitions and synchronization |
| [`orenderer`](libraries/orenderer) | Rendering pipelines and modular rendering features |
| [`omega_engine_core`](libraries/omega_engine_core) | Core engine systems, mathematical utilities, ECS and shared infrastructure |

Each library provides a well-defined layer of functionality and avoids dependencies on higher-level engine systems.

## Omega Engine

Omega Engine integrates the underlying libraries into a graphics-focused engine built around modular systems and data-oriented design.

Its current development focuses on:

- Entity-component architecture and hierarchical transformations
- Camera and scene management
- CPU and GPU asset management
- Asynchronous asset loading and GPU uploads
- Material systems
- Real-time rendering techniques
- Modular rendering pipelines
- Performance monitoring and profiling

### Rendering

The rendering architecture is designed around independent rendering features connected through a dependency-driven render graph.

Current rendering systems include:

| Feature | Description |
| :--- | :--- |
| Physically Based Rendering | Metallic-roughness materials and physically based lighting |
| Image-Based Lighting | Environment maps, irradiance maps and environment prefiltering |
| Atmospheric Rendering | Atmosphere and sky rendering |
| Shadow Mapping | Directional, point and spot light shadows with atlas-based resource management |
| Volumetric Fog | Volume-based lighting and participating media |
| Automatic Exposure | Histogram-based exposure adaptation |
| Tone Mapping | HDR to display-referred color conversion |
| Hardware Ray Tracing | Acceleration structure and ray tracing support within the graphics abstraction and render graph |

## Omega Editor

Omega Editor provides a graphical environment for interacting with the engine, inspecting resources and developing rendering systems.

The editor currently includes:

- Scene hierarchy and entity inspection
- Component editing
- Material and texture inspection
- Model and mesh asset browsing
- Editor camera controls
- Transform gizmos
- Entity selection highlights
- Rendering feature configuration
- CPU and GPU performance monitoring
- Asynchronous startup with an image-based splash screen

The editor is built on top of Omega Engine and uses the same rendering and resource management infrastructure.

## Repository Structure

```text
ographics/
├── libraries/
│   ├── oplatform/
│   ├── ogfx/
│   ├── orendergraph/
│   ├── orenderer/
│   └── omega_engine_core/
│
├── omega_engine/
├── omega_editor/
├── examples/
├── docs/
├── cmake/
│
├── .clang-format
├── .clang-tidy
├── CODE_STYLE.md
├── CMakeLists.txt
├── CMakePresets.json
└── vcpkg.json
```

The project currently uses a monorepo structure to simplify development, integration and experimentation while the libraries and their interfaces continue to evolve.

## Getting Started

### Requirements

The currently provided build configuration targets Windows with the Vulkan backend.

- C++20-compatible compiler
- Visual Studio 2022
- CMake 3.25 or newer
- Vulkan SDK and a compatible graphics driver
- vcpkg

The `VCPKG_ROOT` environment variable must point to the local vcpkg installation.

Project dependencies are managed through the vcpkg manifest.

### Building

Configure the project:

```powershell
cmake --preset windows-x64
```

Build the project in Debug mode:

```powershell
cmake --build --preset windows-debug
```

Or build the Release configuration:

```powershell
cmake --build --preset windows-release
```

A Release with Debug Information configuration is also available:

```powershell
cmake --build --preset windows-relwithdebinfo
```

### Demonstration Assets

The current editor startup sequence loads the Sponza demonstration scene.

The scene must be available at:

```text
omega_editor/assets/models/sponza_glTF/Sponza.gltf
```

Large demonstration assets are intentionally excluded from the repository.

Application resources, including editor fonts, icons and branding, are maintained separately from demonstration and project content.

## Documentation

Technical documentation focuses on the mathematical foundations, architectural decisions and implementation of rendering and engine systems.

The interactive documentation is available through the [Omega Engine website](https://oihan-az.github.io/omega_engine/).

### Rendering Features

| Topic | Documentation |
| :--- | :--- |
| Shadow Map Generation | [Documentation](docs/graphics/features/shadow_map_generation.md) |
| Volumetric Fog | [Documentation](docs/graphics/features/volumetric_fog.md) |

### Engine Systems

| Topic | Documentation |
| :--- | :--- |
| Graphics Asset Management | [Documentation](docs/graphics/systems/graphics_asset_management.md) |

## Development Standards

All first-party C++ code follows the project's [C++ Coding Style](CODE_STYLE.md).

The repository provides two complementary development tools:

| Tool | Responsibility |
| :--- | :--- |
| `.clang-format` | Source formatting, indentation, spacing and line wrapping |
| `.clang-tidy` | Identifier naming conventions and automated code analysis |

The written coding standard also defines conventions that cannot be reliably enforced by automated tools, including comment quality and logical code organization.

## Future Repository Structure

The current monorepo is a deliberate development decision.

As the libraries and their interfaces become more stable, individual libraries may evolve into independent repositories with their own documentation, examples and tests.

```mermaid
flowchart TB
    subgraph Libraries["Independent Libraries"]
        Platform["oplatform"]
        RHI["ogfx"]
        RG["orendergraph"]
        Renderer["orenderer"]
        Core["omega_engine_core"]
    end

    subgraph Application["Omega Engine"]
        Engine["Engine"]
        Editor["Editor"]
    end

    Platform --> Engine
    RHI --> Engine
    RG --> Engine
    Renderer --> Engine
    Core --> Engine
    Engine --> Editor

    classDef library fill:#23262B,stroke:#363B43,color:#E1E4E9
    classDef engine fill:#1B1E22,stroke:#D6A653,color:#D6A653,stroke-width:2px
    classDef editor fill:#D6A653,stroke:#FABD49,color:#141619,stroke-width:2px

    class Platform,RHI,RG,Renderer,Core library
    class Engine engine
    class Editor editor

    style Libraries fill:#141619,stroke:#363B43,color:#E1E4E9
    style Application fill:#141619,stroke:#D6A653,color:#E1E4E9

    linkStyle default stroke:#D6A653,stroke-width:1.5px
```

This separation reflects an important architectural principle: lower-level libraries should remain independently usable without depending on the applications built on top of them.

---

**OGraphics / Omega Engine**

Developed by Oihan Abruña.