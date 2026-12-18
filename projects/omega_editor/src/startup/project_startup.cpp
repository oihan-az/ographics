#include <omega_editor/startup/project_startup.hpp>

#include <omega_editor/project/recent_projects.hpp>

#include <omega_project/project_system.hpp>

#include <stdexcept>
#include <system_error>

namespace omega_editor
{

std::optional<std::filesystem::path> startup_project(const EditorSettings& settings, const RecentProjects& projects,
                                                     const std::optional<EditorSessionRequest>& requested_session)
{
    if (requested_session)
        return requested_session->project_path;

    if (settings.startup_mode != StartupMode::OpenLastProject)
        return std::nullopt;

    const auto* project = projects.last_opened();
    if (!project)
        return std::nullopt;

    std::error_code error;
    if (!std::filesystem::is_regular_file(project->manifest_path, error))
        return std::nullopt;

    // The application must still validate and open the manifest through ProjectSystem
    return project->manifest_path;
}

const omega::Project& open_editor_project(omega::ProjectSystem& projects, const std::filesystem::path& manifest_path,
                                          const SceneTemplateRegistry& templates)
{
    const auto& project = projects.open(manifest_path);

    try
    {
        initial_scene_template(project.desc(), templates);
    }
    catch (...)
    {
        projects.close();
        throw;
    }

    return project;
}

const SceneTemplateRegistration* initial_scene_template(const omega::ProjectDesc& project,
                                                        const SceneTemplateRegistry& templates)
{
    if (project.startup_scene)
        return nullptr;

    if (!project.initial_scene_template)
        return &templates.default_template();

    const auto* scene_template = templates.find(*project.initial_scene_template);
    if (!scene_template)
        throw std::invalid_argument("Unknown initial scene template: " + *project.initial_scene_template);

    return scene_template;
}

} // namespace omega_editor
