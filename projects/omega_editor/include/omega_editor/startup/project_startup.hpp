#ifndef OMEGA_EDITOR_PROJECT_STARTUP_HPP
#define OMEGA_EDITOR_PROJECT_STARTUP_HPP

#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/startup/scene_templates.hpp>

#include <filesystem>
#include <optional>

namespace omega
{

struct ProjectDesc;

} // namespace omega

namespace omega_editor
{

class RecentProjects;

// An empty result means that the project launcher should be shown
std::optional<std::filesystem::path> startup_project(const EditorSettings& settings, const RecentProjects& projects);

// The persisted scene takes priority over an initial template
const SceneTemplate* initial_scene_template(const omega::ProjectDesc& project);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PROJECT_STARTUP_HPP
