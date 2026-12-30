#ifndef OMEGA_EDITOR_PROJECT_LAUNCHER_HPP
#define OMEGA_EDITOR_PROJECT_LAUNCHER_HPP

#include <omega_editor/project/recent_projects.hpp>
#include <omega_editor/project/module_selection.hpp>
#include <omega_editor/project/project_menu_request.hpp>
#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/scene_template/scene_template_registry.hpp>

#include <imgui.h>

#include <filesystem>
#include <functional>
#include <utility>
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
    BrowseDirectory,
    ReturnToLauncher
};

struct ProjectLauncherRequest
{
    ProjectLauncherAction action;
    std::filesystem::path path;
    std::string name;
    std::optional<std::string> template_key = std::nullopt;
    omega::ProjectRuntimeConfig runtime;
};

class ProjectLauncher
{
  public:
    ProjectLauncher(const std::filesystem::path& default_directory, const RecentProjects& projects,
                    const SceneTemplateRegistry& templates, std::span<const EditorModule> catalog = {});

    void render(EditorSettings& settings, RecentProjects& projects, bool native_dialogs, float title_bar_height = 0.0f);
    bool render_editor_dialog(const ProjectMenuRequest& menu, bool native_dialogs, bool opening);

    std::optional<ProjectLauncherRequest> take_request();
    bool take_settings_changed();
    bool take_recent_projects_changed();

    void set_browsed_path(ProjectLauncherAction action, const std::filesystem::path& path);
    void set_error(std::string error);
    void refresh_projects(const RecentProjects& projects);

    using ThumbnailProvider = std::function<std::optional<ImTextureID>(const std::filesystem::path&)>;
    void set_thumbnail_provider(ThumbnailProvider provider) { m_thumbnail = std::move(provider); }

  private:
    void render_contents(EditorSettings& settings, RecentProjects& projects, bool native_dialogs, bool show_branding);
    std::optional<std::string> render_scene_templates(bool selecting);
    void render_recent_projects(RecentProjects& projects);
    void render_create_dialog(bool native_dialogs, bool switching = false);
    void render_open_dialog(bool native_dialogs, bool switching = false);
    void render_switch_confirmation(const ProjectMenuRequest& menu, const char* title);

    void select_template(std::string_view key);
    void submit(ProjectLauncherAction action, const std::string& path, const std::string& name = {});

    ThumbnailProvider m_thumbnail;
    std::unordered_map<std::filesystem::path, bool> m_available_projects;
    std::optional<ProjectLauncherRequest> m_request;

    const SceneTemplateRegistry& m_templates;
    std::span<const EditorModule> m_catalog;
    std::string m_selected_template;
    omega::ProjectRuntimeConfig m_runtime;
    ModuleLocks m_template_locks;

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
