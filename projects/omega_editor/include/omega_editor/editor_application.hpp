#ifndef OMEGA_EDITOR_APPLICATION_HPP
#define OMEGA_EDITOR_APPLICATION_HPP

#include <omega/engine/engine.hpp>

#include <omega/assets/model_importer.hpp>
#include <omega/model/model_system.hpp>

#include <omega/core/loading/loading_sequence.hpp>

#include <omega_editor/startup/splash_screen.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace omega_editor
{

class Editor;
class EditorPipeline;

class EditorApplication
{
  public:
    EditorApplication();
    ~EditorApplication();

    EditorApplication(const EditorApplication&) = delete;
    EditorApplication& operator=(const EditorApplication&) = delete;

    int run();

  private:
    // Application resources
    omega::Engine m_engine;

    omega::ModelImporter m_importer;
    omega::ModelSystem m_models;

    ImGuiLayer m_imgui_layer;
    SplashScreen m_splash;

    std::unique_ptr<Editor> m_editor;

    EditorPipeline* m_pipeline = nullptr;

    // Startup resources
    std::filesystem::path m_asset_directory;

    std::optional<omega::PreparedModel> m_prepared_model;

    omega::Entity m_directional_light;

    bool m_splash_active = false;

    // Startup configuration
    static omega::EngineDesc make_engine_desc();

    void initialize_splash();

    omega::LoadingSequence make_loading_sequence();

    bool run_loading();

    void render_splash(const omega::LoadingSnapshot& loading);

    // Loading operations
    void initialize_engine();

    void prepare_initial_scene(omega::LoadingContext& context);

    void create_initial_scene();

    void create_scene_lights();

    void initialize_editor();

    void initialize_editor_pipeline();
    void install_editor_pipeline(std::string id);
    void apply_scene_pipeline_request();

    // Application state transition
    void transition_to_editor();

    // Normal editor execution
    void run_editor();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_APPLICATION_HPP
