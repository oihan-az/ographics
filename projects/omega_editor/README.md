# Omega Editor

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![Vulkan](https://img.shields.io/badge/Graphics-Vulkan-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**An interactive workspace for scene editing, graphics inspection and rendering development.**

Omega Editor provides a graphical environment for interacting with Omega Engine. It brings scene editing, asset inspection and rendering diagnostics into a single workspace, with previews and tools that operate on the engine's own rendering and resource systems.

## Editor capabilities

- **Scene editing:** entity hierarchy, component inspectors, editor camera navigation, transform gizmos and configurable snapping.
- **Asset inspection:** prefab, mesh, texture and material browsers, with offscreen previews and cached thumbnails.
- **Rendering tools:** technique-specific controls and diagnostic views, including shadow atlas visualization and volumetric fog configuration.
- **Viewport visualization:** selection outlines, occluded mesh highlights, light gizmos and camera frustums.
- **Performance tools:** CPU and GPU profiling, per-feature timings and graphics memory inspection.

The editor separates type-specific inspectors and viewport highlights from general panel and workspace logic. Material and geometry previews reuse the engine's rendering features, while editor overlays and UI composition are handled separately.

## Building

From the workspace root on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.

## Runtime plugins

The Editor discovers plugin packages under the executable's `modules/` directory. Each package lives in its own directory and has a `module.omega-plugin.json` manifest with a `binary` filename. The binary exports `omega_get_editor_module`. During development, build the Editor and its plugins from the same source revision with the same compiler and configuration.

The workspace builds and stages [Omega PBR](../omega_graphics_modules/omega_pbr/README.md) through the `OMEGA_EDITOR_PLUGIN_SOURCES` CMake list. The pipeline plugin supplies scene templates. Separate feature plugins register their runtime features, authoring tools, importers, previews and debug views. Its shaders are staged in the Editor's `shaders/` directory. The Empty Scene template starts with an empty module list and uses Unlit in the viewport.

## Editor targets

| Target | Responsibility |
| --- | --- |
| `omega_editor` | Application, project lifecycle, panels, and viewport and asset authoring tools |
| `omega_editor_ui` | ImGui controls, icons, fonts, styling, and reusable panel layout |
| `omega_editor_imgui` | ImGui context, GLFW input callbacks, Vulkan frame rendering, and texture registration |
| `omega_editor_preview` | Offscreen preview rendering, thumbnail scheduling and caches, and preview provider registration |
| `omega_editor_document` | Scene document, revision-based save tracking, and undoable scene edits |
| `omega_editor_sdk` | Plugin-facing registration and preview helpers. Exposes shared controls and preview provider interfaces |
| [Omega Importing](importing/README.md) | Source-asset tooling |

## Project runtime settings

Select modules and a default game pipeline when creating a project. Basic Scene and Sponza select PBR by default and require it to create their initial scenes.

Use **Project → Settings** to edit the selection. Modules in use by the open scene, saved scenes, or project assets and prefabs are locked. Hover over a locked module to see where it is used. **Save and Reopen** rechecks the selection before persisting it and applies the changes through the normal unsaved-change flow. Viewport modes such as Unlit and Wireframe are selected separately.

## Settings persistence

The project manifest stores render configuration by scene pipeline ID. PBR saves the volumetric fog and shadow settings exposed by the Rendering panel. The Editor writes these changes after a gesture and keeps each pipeline's settings when switching pipelines. Older projects use pipeline defaults.

Editor settings store machine-local asset budgets and eviction timeouts, thumbnail generation, camera navigation controls, viewport snapping, and selection highlight preferences. These settings are saved when leaving the editor session. Per-asset metadata and material data continue to live in the project's asset store.
