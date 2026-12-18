#ifndef OMEGA_EDITOR_PROJECT_MODULES_HPP
#define OMEGA_EDITOR_PROJECT_MODULES_HPP

#include <omega_editor/editor_module.hpp>
#include <omega_project/project_desc.hpp>

#include <span>
#include <vector>

namespace omega_editor
{

std::vector<EditorModule> resolve_project_modules(const omega::ProjectRuntimeConfig& config,
                                                  std::span<const EditorModule> catalog);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PROJECT_MODULES_HPP
