# oplatform

![C++20](https://img.shields.io/badge/C%2B%2B-20-D6A653?style=flat-square&labelColor=141619)
![CMake](https://img.shields.io/badge/Build-CMake-D6A653?style=flat-square&labelColor=141619)

**Windowing and platform integration for graphics applications.**

oplatform provides a consistent interface to the native windowing environment. It separates the lifecycle and configuration of application windows from the graphics resources presented through them, keeping platform-specific implementation details outside the application.

## Capabilities

- Platform runtime initialization and shutdown.
- Window creation, runtime reconfiguration, visibility and window-state management.
- Event polling and file-drop handling.
- Graphics surface creation and discovery of required instance extensions.
- Custom window chrome on Windows, including drag regions and native maximize-button interaction.

The windowing backend is implemented using GLFW, with Vulkan surface integration and Windows-specific handling for custom title bars. Native window handles remain accessible for applications that need direct interoperability.

## Building

From the project directory on Windows, with Visual Studio 2022, CMake 3.25+ and `VCPKG_ROOT` configured:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
```

Use `windows-debug` for a Debug build or `windows-relwithdebinfo` for Release with debug information.
