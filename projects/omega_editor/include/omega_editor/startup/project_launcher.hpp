#ifndef OMEGA_EDITOR_PROJECT_LAUNCHER_HPP
#define OMEGA_EDITOR_PROJECT_LAUNCHER_HPP

#include <omega_editor/project/recent_projects.hpp>
#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/startup/scene_templates.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

namespace omega_editor
{

enum class ProjectLauncherAction
{
    OpenProject,
    CreateProject,
    BrowseProject,
    BrowseDirectory
};

struct ProjectLauncherRequest
{
    ProjectLauncherAction action;
    std::filesystem::path path;
    std::string name;
    std::optional<SceneTemplateId> template_id = std::nullopt;
};

class ProjectLauncher
{
  public:
    ProjectLauncher(const std::filesystem::path& default_directory, const RecentProjects& projects);

    void render(EditorSettings& settings, RecentProjects& projects, bool native_dialogs, float title_bar_height = 0.0f);

    std::optional<ProjectLauncherRequest> take_request();
    bool take_settings_changed();
    bool take_recent_projects_changed();

    void set_browsed_path(ProjectLauncherAction action, const std::filesystem::path& path);
    void set_error(std::string error);
    void refresh_projects(const RecentProjects& projects);

  private:
    std::optional<SceneTemplateId> render_scene_templates(bool selecting);
    void render_recent_projects(RecentProjects& projects);
    void render_create_dialog(bool native_dialogs);
    void render_open_dialog(bool native_dialogs);

    void submit(ProjectLauncherAction action, const std::string& path, const std::string& name = {});

    std::unordered_map<std::filesystem::path, bool> m_available_projects;
    std::optional<ProjectLauncherRequest> m_request;

    SceneTemplateId m_selected_template = SceneTemplateId::Basic;

    std::string m_search;
    std::string m_project_name = "New Project";
    std::string m_create_location;
    std::string m_open_path;
    std::string m_error;

    bool m_settings_changed = false;
    bool m_recent_projects_changed = false;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PROJECT_LAUNCHER_HPP
