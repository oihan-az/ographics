#ifndef OMEGA_EDITOR_PROJECT_STARTUP_HPP
#define OMEGA_EDITOR_PROJECT_STARTUP_HPP

#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/scene_template/scene_template_registry.hpp>

#include <filesystem>
#include <optional>

namespace omega
{

struct ProjectDesc;
class Project;
class ProjectSystem;

} // namespace omega

namespace omega_editor
{

class RecentProjects;

struct EditorSessionRequest
{
    // An empty path explicitly requests the launcher, regardless of startup preferences
    std::optional<std::filesystem::path> project_path;
};

// An empty result means that the project launcher should be shown
std::optional<std::filesystem::path> startup_project(const EditorSettings& settings, const RecentProjects& projects,
                                                     const std::optional<EditorSessionRequest>& requested_session = {});

// Validate editor-specific project metadata before committing to the new session
const omega::Project& open_editor_project(omega::ProjectSystem& projects, const std::filesystem::path& manifest_path,
                                          const SceneTemplateRegistry& templates);

// The persisted scene takes priority over an initial template
const SceneTemplateRegistration* initial_scene_template(const omega::ProjectDesc& project,
                                                        const SceneTemplateRegistry& templates);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PROJECT_STARTUP_HPP
