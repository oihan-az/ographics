#ifndef OMEGA_EDITOR_APPLICATION_HPP
#define OMEGA_EDITOR_APPLICATION_HPP

#include <omega/engine/engine.hpp>
#include <omega_editor/editor_module.hpp>
#include <omega_editor/project/module_usage.hpp>

#include <omega_importing/asset_file_importer.hpp>

#include <omega/core/loading/loading_sequence.hpp>

#include <omega_editor/scene_template/scene_template_registry.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/startup/project_startup.hpp>
#include <omega_editor/startup/splash_screen.hpp>
#include <omega_editor/project/recent_projects.hpp>
#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/settings/editor_storage_paths.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <vector>
#include <string>

namespace omega_editor
{

class ConsoleLog;
class Editor;
class EditorPipeline;
class ProjectLauncher;
struct ProjectLauncherRequest;

class EditorApplication
{
  public:
    EditorApplication(std::span<const EditorModule> catalog, ConsoleLog& log);
    ~EditorApplication();

    EditorApplication(const EditorApplication&) = delete;
    EditorApplication& operator=(const EditorApplication&) = delete;

    // No returned request means the application should exit
    std::optional<EditorSessionRequest> run(const std::optional<EditorSessionRequest>& requested_session = {});

  private:
    // Application resources
    std::span<const EditorModule> m_catalog;
    ConsoleLog& m_console_log;
    std::vector<EditorModule> m_modules;
    std::vector<ModuleTypes> m_module_types;
    omega::Engine m_engine;

    omega::importing::AssetFileImporter m_importer{&m_engine.project_assets()};
    SceneDocument m_scene;
    std::optional<std::filesystem::path> m_pending_scene_open;

    ImGuiLayer m_imgui_layer;
    SplashScreen m_splash;

    std::unique_ptr<Editor> m_editor;

    EditorPipeline* m_pipeline = nullptr;
    bool m_pipeline_uses_prefab = false;
    bool m_thumbnail_pending = false;
    uint64_t m_saved_pipeline_revision = 0;
    uint64_t m_attempted_pipeline_revision = 0;
    bool save_pipeline_configuration();
    void save_workspace_preferences();

    // Startup resources
    std::filesystem::path m_asset_directory;

    bool m_splash_active = false;
    SceneTemplateRegistry m_scene_templates;
    SceneTemplateRegistry m_active_scene_templates;
    std::unique_ptr<SceneTemplate> m_scene_template;

    EditorSettings m_editor_settings;
    RecentProjects m_recent_projects;
    std::optional<EditorStoragePaths> m_storage_paths;
    std::string m_startup_error;

    bool m_settings_writable = false;
    bool m_recent_projects_writable = false;

    // Startup configuration
    static omega::EngineDesc make_engine_desc();

    void open_project(omega::ProjectSystem& projects, const std::filesystem::path& manifest);
    void activate_project_modules();

    void load_editor_configuration();
    void save_editor_settings();
    void save_recent_projects();

    std::filesystem::path default_project_directory() const;
    bool run_project_launcher();
    void persist_launcher_changes(ProjectLauncher& launcher);
    bool apply_launcher_request(ProjectLauncher& launcher, const ProjectLauncherRequest& request,
                                omega::ProjectSystem& projects);

    void configure_startup_window(const oplatform::WindowConfig& config);
    void initialize_startup_pipeline();
    void initialize_splash();

    omega::LoadingSequence make_loading_sequence();

    bool run_loading();

    void render_splash(const omega::LoadingSnapshot& loading);

    // Loading operations
    void initialize_engine();

    SceneTemplateContext scene_template_context();

    void create_initial_scene();

    void open_scene(const std::filesystem::path& relative);
    void finish_scene_open();
    void save_scene(std::filesystem::path relative);
    void new_scene();
    void set_startup_scene(const std::filesystem::path& relative);

    void initialize_editor();

    void initialize_editor_pipeline();
    void bind_module_ui(bool active);
    void install_editor_pipeline(std::string id);
    void apply_scene_pipeline_request();

    // Application state transition
    void transition_to_editor();

    // Normal editor execution
    std::optional<EditorSessionRequest> run_editor();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_APPLICATION_HPP
