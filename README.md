# OGraphics

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)
[![Code Quality](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml/badge.svg)](https://github.com/oihan-az/ographics/actions/workflows/code_quality.yml)

**A modular C++ framework for real-time rendering, general-purpose GPU workloads and engine development.**

Use the rendering libraries independently, compose an application with Omega Engine, or author scenes and assets in Omega Editor.

[Omega documentation](https://oihan-az.github.io/ographics/) · [Get started](https://oihan-az.github.io/ographics/start.html) · [PBR features](https://oihan-az.github.io/ographics/pbr/index.html#features)

## Architecture

```mermaid
flowchart TB
    subgraph EditorTools["Editor and tools · projects/omega_editor"]
        direction TB
        Editor["Omega Editor"]
        SDK["omega_editor_sdk"]
        UI["omega_editor_ui"]
        Importing["Omega Importing"]
        Editor --> SDK
        SDK --> UI
        Editor --> Importing
    end

    subgraph Plugins["Graphics plugins · projects/omega_graphics_modules"]
        direction TB
        PBRPlugin["omega_pbr_plugin"]
        PBREditor["omega_pbr_editor"]
        PBR["Omega PBR runtime"]
        PBRPlugin --> PBREditor
        PBREditor --> PBR
    end

    subgraph EngineModules["Engine and runtime modules · projects/omega_engine"]
        direction TB
        Engine["Omega Engine"]
        Graphics["Omega Graphics"]
        Scene["Omega Scene"]
        Project["Omega Project"]
        Serialization["Omega Serialization"]
        Assets["Omega Assets"]
        ECS["Omega ECS"]
        Core["omega_engine_core"]
        Engine --> Graphics & Scene & Project
        Graphics --> Assets
        Scene --> Serialization & Assets
        Serialization --> ECS
        Project & Assets & ECS --> Core
    end

    subgraph Foundation["Rendering and platform libraries · projects"]
        direction TB
        Renderer["orenderer"]
        Graph["orendergraph"]
        Platform["oplatform"]
        GFX["ogfx"]
        Renderer --> Graph
        Graph & Platform --> GFX
    end

    Editor --> Engine
    Editor -. discovers at startup .-> PBRPlugin
    PBREditor --> SDK
    PBR --> Graphics
    Graphics --> Renderer & Platform

    classDef library fill:#23262B,stroke:#363B43,color:#E1E4E9
    classDef application fill:#1B1E22,stroke:#D6A653,color:#D6A653,stroke-width:2px
    class Editor,Engine,PBRPlugin application
    class SDK,UI,Importing,PBREditor,PBR,Graphics,Scene,Project,Serialization,Assets,ECS,Core,Renderer,Graph,Platform,GFX library

    style EditorTools fill:#181A1E,stroke:#59616D,color:#E1E4E9
    style Plugins fill:#181A1E,stroke:#59616D,color:#E1E4E9
    style EngineModules fill:#181A1E,stroke:#59616D,color:#E1E4E9
    style Foundation fill:#181A1E,stroke:#59616D,color:#E1E4E9
```

Solid arrows point from a consumer to selected build dependencies. The dashed arrow shows runtime discovery. The workspace stages the PBR package, and the Editor activates its registrations when a project enables it.

## Projects

### Rendering and platform libraries

| Project | Role |
| --- | --- |
| [ogfx](projects/ogfx/README.md) | Rendering hardware interface with a Vulkan backend |
| [oplatform](projects/oplatform/README.md) | Windowing, input, and platform integration |
| [orendergraph](projects/orendergraph/README.md) | GPU pass scheduling, resource lifetime, and synchronization |
| [orenderer](projects/orenderer/README.md) | Render pipelines and reusable rendering features |

### Engine and runtime modules

| Project | Role |
| --- | --- |
| [Omega Engine](projects/omega_engine/README.md) | Composes the runtime systems and coordinates their updates |
| [Omega Engine Core](projects/omega_engine/core/README.md) | Shared math, events, filesystem, loading, and profiling utilities |
| [Omega ECS](projects/omega_engine/ecs/README.md) | Entities, component storage, and structural hierarchies |
| [Omega Assets](projects/omega_engine/assets/README.md) | Asset handles, pools, and lifetime primitives |
| [Omega Serialization](projects/omega_engine/serialization/README.md) | Component, hierarchy, and asset persistence contracts |
| [Omega Scene](projects/omega_engine/scene/README.md) | Scenes, prefabs, names, and spatial transforms |
| [Omega Project](projects/omega_engine/project/README.md) | Project manifests, directories, and runtime configuration |
| [Omega Graphics](projects/omega_engine/graphics/README.md) | Cameras, graphics assets, and scene pipeline and renderable contracts |

### Editor and tools

| Project | Role |
| --- | --- |
| [Omega Editor](projects/omega_editor/README.md) | Scene and asset authoring, previews, viewport tools, and plugin discovery |
| [Omega Importing](projects/omega_editor/importing/README.md) | Source-asset conversion to native assets and prefabs |

### Graphics plugins

| Project | Role |
| --- | --- |
| [Omega PBR](projects/omega_graphics_modules/omega_pbr/README.md) | PBR runtime implementation and its Editor companion, packaged together for Editor discovery |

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

## Licensing

Omega's original code is available under the
[PolyForm Noncommercial License 1.0.0](LICENSE).
See [Third-party notices](THIRD_PARTY_NOTICES.md) for material
distributed under separate terms.

For commercial licensing, contact oihan.abruna.zatarain@gmail.com.

## Development

All projects follow the [C++ coding style](CODE_STYLE.md). Automated formatting, coding convention checks and static analysis are integrated into the development workflow.

---

Developed by Oihan Abruña.
