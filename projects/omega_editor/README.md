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

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.


## PBR editor companion

The Editor application activates `omega_pbr_editor` by default. The companion provides the PBR runtime registration, material and component tools, model-to-prefab mapping, rendered previews, scene templates, and shadow debug visualization.

Run `omega_editor --no-pbr` to skip that activation for a session. Start with a new Empty Scene to exercise the generic editor path. Unlit is available as the fallback viewport mode and displays mesh renderables independently of their materials. Projects authored with PBR components or materials require the corresponding registrations to open. The companion and shader bundles are built and packaged with the Editor.
