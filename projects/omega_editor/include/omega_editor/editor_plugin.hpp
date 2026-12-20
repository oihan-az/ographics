#ifndef OMEGA_EDITOR_PLUGIN_HPP
#define OMEGA_EDITOR_PLUGIN_HPP

#include <omega_editor/editor_module.hpp>

#ifdef _WIN32
#define OMEGA_EDITOR_PLUGIN_EXPORT __declspec(dllexport)
#else
#define OMEGA_EDITOR_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif // _WIN32

namespace omega_editor
{

// Plugins use the same SDK, compiler and build configuration as the host
inline constexpr char editor_plugin_query_symbol[] = "omega_get_editor_module";
using EditorPluginQuery = bool (*)(EditorModule*);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PLUGIN_HPP
