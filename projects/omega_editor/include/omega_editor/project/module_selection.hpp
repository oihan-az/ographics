#ifndef OMEGA_EDITOR_MODULE_SELECTION_HPP
#define OMEGA_EDITOR_MODULE_SELECTION_HPP

#include <omega_editor/editor_module.hpp>
#include <omega_editor/project/module_usage.hpp>
#include <omega_project/project_desc.hpp>

namespace omega_editor
{

void draw_module_selection(omega::ProjectRuntimeConfig& config, std::span<const EditorModule> catalog,
                           const ModuleLocks& locks);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODULE_SELECTION_HPP
