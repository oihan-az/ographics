#ifndef OMEGA_EDITOR_APPLICATION_HPP
#define OMEGA_EDITOR_APPLICATION_HPP

#include <omega/engine/engine.hpp>

#include <omega/assets/model_importer.hpp>
#include <omega/model/model_system.hpp>

#include <omega/core/loading/loading_sequence.hpp>

#include <omega_editor/startup/scene_templates.hpp>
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
#include <string>

namespace omega_editor
{

class Editor;
class EditorPipeline;
class ProjectLauncher;
struct ProjectLauncherRequest;

class EditorApplication
{
  public:
    EditorApplication();
    ~EditorApplication();

    EditorApplication(const EditorApplication&) = delete;
    EditorApplication& operator=(const EditorApplication&) = delete;

    // No returned request means the application should exit
    std::optional<EditorSessionRequest> run(const std::optional<EditorSessionRequest>& requested_session = {});

  private:
    // Application resources
    omega::Engine m_engine;

    omega::ModelImporter m_importer;
    omega::ModelSystem m_models;
    SceneDocument m_scene;
    std::optional<std::filesystem::path> m_pending_scene_open;

    ImGuiLayer m_imgui_layer;
    SplashScreen m_splash;

    std::unique_ptr<Editor> m_editor;

    EditorPipeline* m_pipeline = nullptr;

    // Startup resources
    std::filesystem::path m_asset_directory;

    std::optional<omega::PreparedModel> m_prepared_model;
    std::optional<omega::ModelHandle> m_template_model;

    omega::Entity m_directional_light;

    bool m_splash_active = false;
    const SceneTemplate* m_scene_template = nullptr;

    EditorSettings m_editor_settings;
    RecentProjects m_recent_projects;
    std::optional<EditorStoragePaths> m_storage_paths;
    std::string m_startup_error;

    bool m_settings_writable = false;
    bool m_recent_projects_writable = false;

    // Startup configuration
    static omega::EngineDesc make_engine_desc();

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

    void prepare_initial_scene(omega::LoadingContext& context, const std::filesystem::path& model_path);

    void create_initial_scene();

    void open_scene(const std::filesystem::path& relative);
    void finish_scene_open();
    void save_scene(std::filesystem::path relative);
    void new_scene();
    void set_startup_scene(const std::filesystem::path& relative);
    bool has_unsaved_changes(bool include_project_assets);
    void refresh_scene_atmosphere();

    void create_scene_lights();
    void create_sponza_lights();

    void initialize_editor();

    void initialize_editor_pipeline();
    void install_editor_pipeline(std::string id);
    void apply_scene_pipeline_request();

    // Application state transition
    void transition_to_editor();

    // Normal editor execution
    std::optional<EditorSessionRequest> run_editor();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_APPLICATION_HPP
