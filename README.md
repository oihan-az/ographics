# OGraphics

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)
[![Code Quality](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml/badge.svg)](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml)

**A modular C++ framework for real-time rendering, general-purpose GPU workloads and engine development.**

OGraphics brings together a set of independently structured C++ projects covering graphics programming, rendering architecture and engine development. The workspace provides a common environment for building and integrating them.

## Architecture

```mermaid
flowchart BT
    GFX["ogfx"] --> Platform["oplatform"]
    GFX --> Graph["orendergraph"]
    GFX --> Renderer["orenderer"]
    Graph --> Renderer
    Platform --> Engine["Omega Engine"]
    Renderer --> Graphics["Omega Graphics"]
    Graphics --> Engine
    Graphics --> PBR["Omega PBR"]
    PBR --> Editor
    PBR --> Importing
    Core["omega_engine_core"] --> ECS["Omega ECS"]
    Core --> Engine
    ECS --> Serialization["Omega Serialization"]
    Core --> Serialization
    Serialization --> Engine
    Serialization --> Scene["Omega Scene"]
    Scene --> Engine
    Core --> Project["Omega Project"]
    Project --> Engine
    Project --> Editor
    Core --> Assets["Omega Assets"]
    Assets --> Engine
    Assets --> Scene
    ECS --> Engine
    ECS --> Importing
    ECS --> Editor
    Engine --> Importing["Omega Importing"]
    Engine --> Editor["Omega Editor"]
    Importing --> Editor

    classDef library fill:#23262B,stroke:#363B43,color:#E1E4E9
    classDef engine fill:#1B1E22,stroke:#D6A653,color:#D6A653,stroke-width:2px
    classDef editor fill:#D6A653,stroke:#FABD49,color:#141619,stroke-width:2px

    class GFX,Platform,Graph,Renderer,Core,ECS,Serialization,Assets,Scene,Project,Graphics,PBR,Importing library
    class Engine engine
    class Editor editor

    linkStyle default stroke:#D6A653,stroke-width:1.5px
```

Arrows indicate how the architectural layers build on one another, from foundational projects to higher-level applications.

## Projects

- [ogfx](projects/ogfx/README.md)
- [oplatform](projects/oplatform/README.md)
- [orendergraph](projects/orendergraph/README.md)
- [orenderer](projects/orenderer/README.md)
- [Omega Engine Core](projects/omega_engine/core/README.md)
- [Omega ECS](projects/omega_engine/ecs/README.md)
- [Omega Assets](projects/omega_engine/assets/README.md)
- [Omega Serialization](projects/omega_engine/serialization/README.md)
- [Omega Scene](projects/omega_engine/scene/README.md)
- [Omega Project](projects/omega_engine/project/README.md)
- [Omega Graphics](projects/omega_engine/graphics/README.md)
- [Omega PBR](projects/omega_graphics_modules/omega_pbr/runtime/README.md)
- [Omega Engine](projects/omega_engine/README.md)
- [Omega Importing](projects/omega_editor/importing/README.md)
- [Omega Editor](projects/omega_editor/README.md)

## Repository layout

Engine composition and its modules live under `projects/omega_engine/`. Editor and Importing live under `projects/omega_editor/`. Graphics implementations live under `projects/omega_graphics_modules/`, with each module's runtime and editor companion together. The CMake targets and public header names identify modules independently of their directory locations.

## Building

### Requirements

- Visual Studio 2022 with the Desktop development with C++ workload.
- CMake 3.25 or newer.
- Git and vcpkg.
- A Vulkan-compatible graphics driver for rendering applications.

### Configure and build

From the workspace root in PowerShell, initialize the configured vcpkg toolchain (or set `VCPKG_ROOT` to an existing installation):

```powershell
. .\scripts\bootstrap_vcpkg.ps1
cmake --preset windows-x64
cmake --build --preset windows-release
```

The `windows-debug` and `windows-relwithdebinfo` build presets provide the other build configurations. Individual projects can also be configured from their own directories. Run `cmake --list-presets` to list the available workspace configurations.

## Development

All projects follow the [C++ coding style](CODE_STYLE.md). Automated formatting, coding convention checks and static analysis are integrated into the development workflow.

---

Developed by Oihan Abruña.
