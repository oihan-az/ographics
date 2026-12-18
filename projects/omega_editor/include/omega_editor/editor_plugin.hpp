#ifndef OMEGA_EDITOR_PLUGIN_HPP
#define OMEGA_EDITOR_PLUGIN_HPP

#include <omega_editor/editor_module.hpp>

#include <cstdint>

#ifdef _WIN32
#define OMEGA_EDITOR_PLUGIN_EXPORT __declspec(dllexport)
#else
#define OMEGA_EDITOR_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif // _WIN32

namespace omega_editor
{

// Plugins use the same SDK, compiler and build configuration as the host
inline constexpr uint32_t editor_plugin_abi = 2;
inline constexpr char editor_plugin_query_symbol[] = "omega_query_editor_plugin";
using EditorPluginQuery = bool (*)(uint32_t, EditorModule*);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PLUGIN_HPP
