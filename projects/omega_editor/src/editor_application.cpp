#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/editor_application.hpp>

#ifdef _WIN32
#include "windows_taskbar.hpp"
#endif // _WIN32

#include <omega_editor/project/project_modules.hpp>
#include <omega_editor/project/module_selection.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/centered_modal.hpp>
#include <omega_editor/widgets/primary_button.hpp>
#include <omega_serialization/asset/component_asset_references.hpp>
#include <omega_importing/register_asset_file_importers.hpp>

#include <omega_editor/editor.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_editor/scene/scene_dialog.hpp>

#include <omega/core/filesystem/path.hpp>
#include <omega_editor/layout/title_bar.hpp>

#include <omega_editor/rendering/ui_only_pipeline.hpp>
#include <omega_editor/startup/project_launcher.hpp>
#include "startup/launcher_thumbnails.hpp"
#include <omega_editor/startup/project_startup.hpp>
#include <omega_editor/settings/editor_settings_serializer.hpp>

#include <oplatform/file_dialog.hpp>
#include <oplatform/user_directories.hpp>
#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/rendering/register_viewport_pipelines.hpp>

#include <omega/core/loading/loading_executor.hpp>

#include <omega_graphics/features/presentation/to_swapchain_feature.hpp>

#include <ImGuizmo.h>
#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <utility>
#include <variant>
#include <type_traits>

namespace omega_editor
{

// ============================================================
// Application lifetime
// ============================================================
namespace
{

class EmptySceneTemplate final : public SceneTemplate
{
  public:
    void instantiate(SceneTemplateContext) override {}
};

SceneTemplateRegistry make_scene_templates(std::span<const EditorModule> modules)
{
    SceneTemplateRegistry templates;
    templates.register_template<EmptySceneTemplate>(
        {.key = "empty", .name = "Empty Scene", .description = "Start with an empty scene"});
    for (const auto& module : modules)
    {
        if (module.register_scene_templates)
            templates.register_module_templates(module.runtime.id, module.register_scene_templates);
    }
    return templates;
}

enum class ProjectSettingsSection
{
    Plugins,
    Assets
};

struct ProjectSettingsDraft
{
    omega::ProjectRuntimeConfig runtime;
    omega::AssetBudget asset_budget;
    ProjectSettingsSection section = ProjectSettingsSection::Plugins;
};

bool draw_project_settings(std::optional<ProjectSettingsDraft>& draft, std::span<const EditorModule> catalog,
                           const ModuleLocks& locks, Editor& editor, const omega::ProjectRuntimeConfig& current_runtime)
{
    if (!widgets::begin_centered_modal("Project Settings", ImVec2(540.0f, 400.0f)))
        return false;

    const auto section_button = [&](ProjectSettingsSection section, const char* label, icons::DrawIcon icon)
    {
        const auto color = draft->section == section ? ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive)
                                                     : ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        if (widgets::icon_text_button(label, icon, ImVec2(104.0f, ImGui::GetFrameHeight()), ImGui::GetTextLineHeight()))
            draft->section = section;
        ImGui::PopStyleColor();
    };
    section_button(ProjectSettingsSection::Plugins, "Plugins", icons::draw_module);
    ImGui::SameLine();
    section_button(ProjectSettingsSection::Assets, "Assets", icons::draw_open_folder);
    ImGui::Separator();

    const bool plugins = draft->section == ProjectSettingsSection::Plugins;
    const char* fields_id = plugins ? "##ProjectPluginSettings" : "##ProjectAssetSettings";
    const float body_height = std::max(1.0f, ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing());
    if (ImGui::BeginChild(fields_id, ImVec2(0.0f, body_height)))
    {
        if (plugins)
            draw_module_selection(draft->runtime, catalog, locks);
        else
            editor.render_asset_settings(draft->asset_budget);
    }
    ImGui::EndChild();

    constexpr float cancel_width = 88.0f;
    constexpr float save_width = 140.0f;
    const float footer_width = cancel_width + save_width + ImGui::GetStyle().ItemSpacing.x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - footer_width));
    if (ImGui::Button("Cancel", ImVec2(cancel_width, 0.0f)) || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        draft.reset();
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    const char* save_label = draft && draft->runtime != current_runtime ? "Save and Reopen" : "Save";
    const bool save = draft && widgets::primary_button(save_label, ImVec2(save_width, 0.0f));
    if (save)
        ImGui::CloseCurrentPopup();

    ImGui::EndPopup();
    return save;
}

} // namespace

EditorApplication::EditorApplication(std::span<const EditorModule> catalog, ConsoleLog& log)
    : m_catalog(catalog),
      m_console_log(log),
      m_engine(make_engine_desc()),
      m_scene(m_engine.entities(), m_engine.components(), m_engine.hierarchy(), m_engine.component_serializers()),
      m_splash(m_engine.graphics(), m_imgui_layer),
      m_asset_directory(OMEGA_ASSET_DIR)
{
    m_scene_templates = make_scene_templates(m_catalog);
}

void EditorApplication::open_project(omega::ProjectSystem& projects, const std::filesystem::path& manifest)
{
    const auto& project = projects.open(manifest);
    try
    {
        const auto modules =
            resolve_project_modules(project.desc().runtime.value_or(omega::ProjectRuntimeConfig{}), m_catalog);
        const auto templates = make_scene_templates(modules);
        initial_scene_template(project.desc(), templates);
    }
    catch (...)
    {
        projects.close();
        throw;
    }
}

void EditorApplication::activate_project_modules()
{
    const auto config = m_engine.projects().active_project()->desc().runtime.value_or(omega::ProjectRuntimeConfig{});
    m_modules = resolve_project_modules(config, m_catalog);
    m_active_scene_templates = make_scene_templates(m_modules);

    auto& graphics = m_engine.graphics();
    auto& components = m_engine.component_serializers();
    auto& assets = m_engine.asset_serializers();
    auto component_types = components.registered_types();
    auto asset_keys = assets.registered_keys();
    for (const auto& module : m_modules)
    {
        omega::register_runtime_modules(std::span(&module.runtime, 1), components, assets, graphics);
        ModuleTypes types{std::string(module.runtime.id)};
        auto updated_components = components.registered_types();
        for (const auto& [key, type] : updated_components)
        {
            if (!component_types.contains(key))
                types.components.emplace(key, type);
        }
        auto updated_assets = assets.registered_keys();
        std::ranges::set_difference(updated_assets, asset_keys, std::back_inserter(types.assets));
        m_module_types.push_back(std::move(types));
        component_types = std::move(updated_components);
        asset_keys = std::move(updated_assets);
    }

    if (config.default_pipeline)
    {
        const auto& pipelines = graphics.scene_pipelines().entries();
        const auto entry = std::find_if(pipelines.begin(), pipelines.end(),
                                        [&](const auto& pipeline) { return pipeline.id == *config.default_pipeline; });
        if (entry == pipelines.end())
            throw std::logic_error("Selected modules did not register the default pipeline: " +
                                   *config.default_pipeline);
    }

    omega::importing::register_asset_file_importers(m_importer, graphics.assets());
    for (const auto& module : m_modules)
    {
        if (module.register_importers)
            module.register_importers(m_engine, m_importer);
    }

    const bool wireframe = ogfx::has_flag(graphics.device().enabled_features(), ogfx::DeviceFeature::NonSolidFill);
    register_viewport_pipelines(graphics.scene_pipelines(), wireframe);
}

EditorApplication::~EditorApplication() = default;

omega::EngineDesc EditorApplication::make_engine_desc()
{
    omega::EngineDesc desc;

    desc.application_name = "Omega Editor";

    desc.window = {.width = 720,
                   .height = 405,

                   .title = "Omega Engine",

                   .resizable = false,
                   .fullscreen = false,
                   .custom_title_bar = false,

                   .decorated = false,
                   .floating = true,
                   .visible = false,
                   .centered = true};

    desc.max_frames_in_flight = 2;

    return desc;
}

std::optional<EditorSessionRequest> EditorApplication::run(const std::optional<EditorSessionRequest>& requested_session)
{
    load_editor_configuration();
#ifdef _WIN32
    set_windows_editor_icon(m_engine.platform().window());
    if (m_recent_projects_writable)
        update_windows_jump_list(m_recent_projects);
#endif // _WIN32

    if (const auto manifest = startup_project(m_editor_settings, m_recent_projects, requested_session))
    {
        try
        {
            open_project(m_engine.projects(), *manifest);
        }
        catch (const std::exception& error)
        {
            const char* message =
                requested_session ? "Could not open requested project: " : "Could not reopen the last project: ";
            m_startup_error += std::string(message) + error.what() + '\n';
        }
    }
    else if (!requested_session && m_editor_settings.startup_mode == StartupMode::OpenLastProject &&
             m_recent_projects.last_opened())
    {
        m_startup_error += "The last project is unavailable. Select another project.\n";
    }

    if (!m_engine.projects().has_active_project())
    {
        configure_startup_window({.width = 960,
                                  .height = 620,
                                  .title = "Omega Editor - Projects",
                                  .resizable = false,
                                  .decorated = true,
                                  .floating = false,
                                  .custom_title_bar = true});

        initialize_startup_pipeline();
        m_engine.platform().window().show();

        if (!run_project_launcher())
        {
            m_engine.wait();
            return std::nullopt;
        }

        configure_startup_window({.width = 720,
                                  .height = 405,
                                  .title = "Omega Engine",
                                  .resizable = false,
                                  .decorated = false,
                                  .floating = true,
                                  .custom_title_bar = false});
    }

    activate_project_modules();
    auto& projects = m_engine.projects();
    const auto& project_desc = projects.active_project()->desc();
    if (const auto* registration = initial_scene_template(project_desc, m_active_scene_templates))
    {
        if (!project_desc.asset_budget && registration->desc.initial_budget)
            projects.save_asset_budget(*registration->desc.initial_budget);
        m_scene_template = registration->create();
    }
    if (project_desc.asset_budget)
        m_engine.graphics().assets().budget() = EditorSettingsSerializer::read_budget(*project_desc.asset_budget);

    initialize_splash();

    if (!run_loading())
    {
        m_engine.wait();
        return std::nullopt;
    }

    m_scene_template.reset();

    if (const auto* project = m_engine.projects().active_project())
    {
        try
        {
            m_recent_projects.record_opened(*project);
            save_recent_projects();
        }
        catch (const std::exception& error)
        {
            std::cerr << "Could not save recent project history: " << error.what() << '\n';
        }
    }

    m_engine.platform().window().show();

    auto next_session = run_editor();
    save_pipeline_configuration();
    save_workspace_preferences();

    // Complete all submitted GPU work before releasing session-owned resources
    m_engine.wait();
    m_engine.platform().window().hide();

    // The scene pipeline references the editor; thumbnail caches reference ImGui
    m_engine.graphics().renderer().clear_pipelines();
    m_pipeline = nullptr;
    m_pipeline_uses_prefab = false;

    m_editor.reset();
    bind_module_ui(false);
    m_imgui_layer.shutdown();

    return next_session;
}

// ============================================================
// Global editor configuration
// ============================================================
void EditorApplication::load_editor_configuration()
{
    try
    {
        m_storage_paths = default_editor_storage_paths();
    }
    catch (const std::exception& error)
    {
        m_startup_error = std::string("Editor settings directory unavailable: ") + error.what() + '\n';
        return;
    }

    try
    {
        m_editor_settings = EditorSettingsSerializer::load(m_storage_paths->settings_file());
        m_engine.graphics().assets().budget() = m_editor_settings.workspace.asset_budget;
        m_settings_writable = true;
    }
    catch (const std::exception& error)
    {
        m_startup_error += std::string("Could not load editor settings: ") + error.what() + '\n';
    }

    try
    {
        m_recent_projects.load(m_storage_paths->recent_projects_file());
        m_recent_projects_writable = true;
    }
    catch (const std::exception& error)
    {
        m_startup_error += std::string("Could not load recent projects: ") + error.what() + '\n';
    }

    if (!m_startup_error.empty())
        std::cerr << m_startup_error;
}

void EditorApplication::save_editor_settings()
{
    if (!m_storage_paths || !m_settings_writable)
        throw std::runtime_error("Editor settings were not loaded safely; the existing file has been preserved");

    EditorSettingsSerializer::save(m_storage_paths->settings_file(), m_editor_settings);
}

void EditorApplication::save_workspace_preferences()
{
    if (!m_settings_writable || !m_editor)
        return;

    try
    {
        auto preferences = m_editor->preferences();
        // Keep project overrides out of the default settings for other projects
        if (const auto* project = m_engine.projects().active_project(); project && project->desc().asset_budget)
            preferences.asset_budget = m_editor_settings.workspace.asset_budget;
        m_editor_settings.workspace = preferences;
        save_editor_settings();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Could not save workspace preferences: " << error.what() << '\n';
    }
}

bool EditorApplication::save_pipeline_configuration()
{
    const auto revision = m_scene.pipeline_configuration_revision();
    if (!m_pipeline || !m_editor || m_pipeline_uses_prefab || revision == m_saved_pipeline_revision)
        return true;

    m_attempted_pipeline_revision = revision;
    try
    {
        auto settings = m_pipeline->scene_configuration();
        if (!settings.is_null())
        {
            m_engine.projects().save_pipeline_configuration(std::string(m_editor->active_scene_pipeline()),
                                                            std::move(settings));
        }
        m_saved_pipeline_revision = revision;
        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Could not save pipeline configuration: " << error.what() << '\n';
        return false;
    }
}

void EditorApplication::save_recent_projects()
{
    if (!m_storage_paths || !m_recent_projects_writable)
        throw std::runtime_error("Recent projects were not loaded safely; the existing file has been preserved");

    m_recent_projects.save(m_storage_paths->recent_projects_file());
#ifdef _WIN32
    update_windows_jump_list(m_recent_projects);
#endif // _WIN32
}

// ============================================================
// Project launcher
// ============================================================
std::filesystem::path EditorApplication::default_project_directory() const
{
    std::filesystem::path default_directory;
    if (m_editor_settings.default_project_directory)
    {
        default_directory = *m_editor_settings.default_project_directory;
    }
    else
    {
        try
        {
            default_directory = oplatform::user_home_directory();
            const auto documents = default_directory / "Documents";
            std::error_code error;
            if (std::filesystem::is_directory(documents, error))
                default_directory = documents;
        }
        catch (const std::exception&)
        {
            // The user can still select or enter a project location
        }
    }

    return default_directory;
}

bool EditorApplication::run_project_launcher()
{
    using namespace std::chrono_literals;

    LauncherThumbnails thumbnails(m_engine.graphics(), m_imgui_layer);
    ProjectLauncher launcher(default_project_directory(), m_recent_projects, m_scene_templates, m_catalog);
    launcher.set_thumbnail_provider([&thumbnails](const auto& manifest) { return thumbnails.get(manifest); });
    const TitleBar title_bar;
    launcher.set_error(m_startup_error);

    while (!m_engine.should_close())
    {
        if (!m_engine.start_frame())
        {
            std::this_thread::sleep_for(8ms);
            continue;
        }

        thumbnails.begin_frame();
        m_imgui_layer.begin_frame();
        const float title_bar_height = title_bar.render(m_engine.platform().window(), "Omega Editor", false);
        launcher.render(m_editor_settings, m_recent_projects, oplatform::file_dialogs_supported(), title_bar_height);
        m_imgui_layer.end_frame();

        m_engine.render();
        m_engine.end_frame();

        persist_launcher_changes(launcher);

        if (m_engine.should_close())
            return false;

        if (const auto request = launcher.take_request())
        {
            if (apply_launcher_request(launcher, *request, m_engine.projects()))
                return true;
        }

        std::this_thread::sleep_for(8ms);
    }

    return false;
}

void EditorApplication::persist_launcher_changes(ProjectLauncher& launcher)
{
    // Writes are handled outside rendering frames
    if (launcher.take_settings_changed())
    {
        try
        {
            save_editor_settings();
        }
        catch (const std::exception& error)
        {
            launcher.set_error(std::string("Could not save editor settings: ") + error.what());
        }
    }

    if (launcher.take_recent_projects_changed())
    {
        try
        {
            save_recent_projects();
        }
        catch (const std::exception& error)
        {
            launcher.set_error(std::string("Could not save recent projects: ") + error.what());
        }
    }
}

bool EditorApplication::apply_launcher_request(ProjectLauncher& launcher, const ProjectLauncherRequest& request,
                                               omega::ProjectSystem& projects)
{
    try
    {
        switch (request.action)
        {
        case ProjectLauncherAction::ReturnToLauncher:
            return false;

        case ProjectLauncherAction::OpenProject:
            open_project(projects, request.path);
            return true;

        case ProjectLauncherAction::CreateProject:
        {
            const auto* scene_template = request.template_key ? m_scene_templates.find(*request.template_key)
                                                              : &m_scene_templates.default_template();
            if (!scene_template)
                throw std::invalid_argument("Unknown initial scene template");

            const auto modules = resolve_project_modules(request.runtime, m_catalog);
            const auto templates = make_scene_templates(modules);
            if (!templates.find(scene_template->desc.key))
                throw std::invalid_argument("Enable the modules required by the selected template");
            for (const auto& id : scene_template->desc.required_modules)
            {
                if (std::ranges::find(request.runtime.modules, id) == request.runtime.modules.end())
                    throw std::invalid_argument("Template requires module: " + id);
            }

            // Reject incomplete external packs before creating a project directory
            if (scene_template->desc.validate_assets)
                scene_template->desc.validate_assets(m_asset_directory);

            const auto& project = projects.create({
                .name = request.name,
                .location = request.path,
                .initial_scene_template = scene_template->desc.key,
                .runtime = request.runtime,
            });
            try
            {
                m_editor_settings.default_project_directory = project.root_directory().parent_path();
                save_editor_settings();
            }
            catch (const std::exception& error)
            {
                std::cerr << "Could not save the default project directory: " << error.what() << '\n';
            }

            return true;
        }

        case ProjectLauncherAction::BrowseProject:
        case ProjectLauncherAction::BrowseDirectory:
        {
            const bool select_directory = request.action == ProjectLauncherAction::BrowseDirectory;
            oplatform::FileDialogDesc desc{};
            desc.mode =
                select_directory ? oplatform::FileDialogMode::SelectDirectory : oplatform::FileDialogMode::OpenFile;
            desc.title = select_directory ? "Select project location" : "Open Omega project";
            desc.initial_directory = select_directory ? request.path : request.path.parent_path();

            if (desc.initial_directory.empty() && m_editor_settings.default_project_directory)
                desc.initial_directory = *m_editor_settings.default_project_directory;

            if (!select_directory)
                desc.filters = {{"Omega projects", "*.omega"}};

            if (const auto path = oplatform::show_file_dialog(m_engine.platform().window(), desc))
                launcher.set_browsed_path(request.action, *path);

            return false;
        }
        }
    }
    catch (const std::exception& error)
    {
        launcher.set_error(error.what());
        launcher.refresh_projects(m_recent_projects);
    }

    return false;
}

// ============================================================
// Startup window and pipeline
// ============================================================
void EditorApplication::configure_startup_window(const oplatform::WindowConfig& config)
{
    auto& window = m_engine.platform().window();

    m_engine.wait();

    window.hide();
    window.configure(config);
    window.center();
    window.poll_events();

    if (window.width() == 0 || window.height() == 0)
        throw std::runtime_error("Invalid startup window dimensions");

    m_engine.graphics().recreate_swapchain(window.width(), window.height());
}

void EditorApplication::initialize_startup_pipeline()
{
    auto& graphics = m_engine.graphics();
    auto& renderer = graphics.renderer();

    if (renderer.has_active_pipeline())
        return;

    UIOnlyPipelineDesc desc{.imgui_layer = m_imgui_layer, .platform = m_engine.platform(), .graphics = graphics};

    const auto index = renderer.pipeline_count();
    renderer.create_pipeline<UIOnlyPipeline>();
    renderer.set_active_pipeline(index);
    renderer.setup<UIOnlyPipeline>(desc);
    renderer.compile();
}

void EditorApplication::initialize_splash()
{
    initialize_startup_pipeline();

    const auto image_path = m_asset_directory / "branding" / "splash.png";

    if (!m_splash.initialize(image_path))
    {
        std::cerr << "Splash image unavailable. "
                  << "Using fallback branding.\n";
    }

    m_splash_active = true;

    m_engine.platform().window().show();
}

// ============================================================
// Loading sequence
// ============================================================
omega::LoadingSequence EditorApplication::make_loading_sequence()
{
    omega::LoadingSequence sequence;

    sequence.add_stage({.name = "Initializing engine resources...",
                        .weight = 1.0f,

                        .thread = omega::LoadingThread::Main,

                        .execute = [this](omega::LoadingContext&)
                        {
                            initialize_engine();
                        }});

    if (m_scene_template)
        m_scene_template->add_loading_stages(sequence, scene_template_context());

    sequence.add_stage({.name = "Creating scene...",
                        .weight = 1.0f,

                        .thread = omega::LoadingThread::Main,

                        .execute = [this](omega::LoadingContext&)
                        {
                            create_initial_scene();
                        }});

    sequence.add_stage({.name = "Initializing editor...",
                        .weight = 2.0f,

                        .thread = omega::LoadingThread::Main,

                        .execute = [this](omega::LoadingContext&)
                        {
                            initialize_editor();
                        }});

    // This must remain the final loading stage
    //
    // It stops splash rendering and replaces its pipeline
    // with the normal editor rendering pipeline
    sequence.add_stage({.name = "Preparing rendering pipelines...",
                        .weight = 3.0f,

                        .thread = omega::LoadingThread::Main,

                        .execute = [this](omega::LoadingContext&)
                        {
                            transition_to_editor();
                        }});

    return sequence;
}

bool EditorApplication::run_loading()
{
    using namespace std::chrono_literals;

    omega::LoadingExecutor executor;

    executor.start(make_loading_sequence());

    while (executor.is_running() && m_splash_active && !m_engine.should_close())
    {
        // Render the current loading state before
        // dispatching potentially blocking main-thread work
        render_splash(executor.snapshot());

        if (m_engine.should_close())
            break;

        executor.update();

        std::this_thread::sleep_for(8ms);
    }

    if (m_engine.should_close())
    {
        executor.request_cancellation();
    }

    // The worker must finish before the application
    // proceeds or destroys any resources
    executor.wait();

    executor.rethrow_if_failed();

    return executor.is_completed() && !m_engine.should_close();
}

void EditorApplication::render_splash(const omega::LoadingSnapshot& loading)
{
    if (!m_engine.start_frame())
        return;

    m_imgui_layer.begin_frame();

    m_splash.render(loading);

    m_imgui_layer.end_frame();

    m_engine.render();

    m_engine.end_frame();
}

// ============================================================
// Engine initialization
// ============================================================
void EditorApplication::initialize_engine()
{
    m_engine.initialize();

    if (const auto* project = m_engine.projects().active_project())
        m_engine.project_assets().open(project->assets_directory());
}

SceneTemplateContext EditorApplication::scene_template_context()
{
    return {.entities = m_engine.entities(),
            .components = m_engine.components(),
            .importer = m_importer,
            .prefabs = m_engine.prefabs(),
            .assets = m_engine.project_assets(),
            .asset_directory = m_asset_directory,
            .project_directory = m_engine.projects().active_project()->root_directory()};
}

// ============================================================
// Scene creation
// ============================================================
void EditorApplication::create_initial_scene()
{
    const auto* project = m_engine.projects().active_project();
    if (!project)
        throw std::logic_error("Cannot initialize a scene without an active project");

    if (project->desc().startup_scene)
    {
        open_scene(*project->desc().startup_scene);
        m_engine.update();
        finish_scene_open();
        return;
    }

    if (!m_scene_template)
        throw std::logic_error("Initial scene template has not been selected");

    m_scene_template->instantiate(scene_template_context());

    // Seed once, before the editor constructs the scene pipeline. A retry preserves saved edits
    if (const auto* registration = initial_scene_template(project->desc(), m_active_scene_templates))
    {
        for (const auto& [id, settings] : registration->desc.initial_configurations)
        {
            if (!project->desc().pipeline_configurations.contains(id))
                m_engine.projects().save_pipeline_configuration(id, settings);
        }
    }

    // Choose a name without overwriting an existing scene in a legacy project
    std::filesystem::path initial = std::filesystem::path("Scenes") / "Main.scene";
    for (uint32_t index = 2; std::filesystem::exists(project->resolve_scene_path(initial)); ++index)
        initial = std::filesystem::path("Scenes") / ("Main_" + std::to_string(index) + ".scene");

    // There is no scene pipeline yet; commit the initial scene before capturing it
    m_engine.update();
    save_scene(initial);
}

void EditorApplication::open_scene(const std::filesystem::path& relative)
{
    const auto* project = m_engine.projects().active_project();
    const auto path = project->resolve_scene_path(relative);

    const auto desc = omega::SceneSerializer::load(path);
    const auto context = omega::make_component_serialization_context(m_engine.project_assets().registry());

    m_scene.replace(desc, context);
    m_pending_scene_open = relative;
    if (m_editor)
        m_editor->reset_scene_selection();
}

void EditorApplication::finish_scene_open()
{
    if (auto relative = std::exchange(m_pending_scene_open, std::nullopt))
    {
        m_scene.mark_saved(*relative);
        set_startup_scene(*relative);
    }
}

void EditorApplication::save_scene(std::filesystem::path relative)
{
    const auto* project = m_engine.projects().active_project();
    const auto path = project->resolve_scene_path(relative);
    std::filesystem::create_directories(path.parent_path());

    // The caller has committed the world with the normal engine update
    auto& assets = m_engine.project_assets();
    auto context = omega::make_component_serialization_context(assets.registry());
    context.write_asset = [&](omega::ErasedHandle handle) -> omega::PersistentAssetId
    {
        if (const auto* id = assets.registry().find_id(handle); id && !assets.is_pending(handle))
            return *id;

        return assets.persist(handle);
    };

    auto desc = m_scene.capture(context);
    omega::SceneSerializer::save(path, desc);
    m_scene.mark_saved(relative);
    if (m_editor)
        m_editor->note_saved_scene(relative);
    set_startup_scene(relative);
    // Initial template saves precede pipeline setup. Defer until a viewport exists
    m_thumbnail_pending = true;
}

void EditorApplication::new_scene()
{
    m_scene.replace({}, omega::make_component_serialization_context(m_engine.project_assets().registry()));
    m_editor->reset_scene_selection();
}

void EditorApplication::set_startup_scene(const std::filesystem::path& relative)
{
    auto& projects = m_engine.projects();
    const auto previous = projects.active_project()->desc().startup_scene;
    if (previous == relative)
        return;

    projects.set_startup_scene(relative);
    try
    {
        projects.save();
    }
    catch (...)
    {
        projects.set_startup_scene(previous);
        throw;
    }
}

// ============================================================
// Editor initialization
// ============================================================
void EditorApplication::initialize_editor()
{
    m_editor = std::make_unique<Editor>(m_engine, m_scene, m_importer, m_modules, m_console_log);

    m_editor->apply_preferences(m_editor_settings.workspace);
    m_editor->initialize();
    m_scene.exclude(m_editor->editor_camera());

    // Copy the saved opening shot to the movable editor camera. Leave the authored camera intact
    const auto& desc = m_engine.projects().active_project()->desc();
    if (!desc.initial_scene_template)
        return;
    const auto* entry = m_active_scene_templates.find(*desc.initial_scene_template);
    if (!entry || entry->desc.opening_camera.empty())
        return;

    auto& components = m_engine.components();
    const auto editor = m_editor->editor_camera();
    for (const auto entity : components.entities_with<omega::PerspectiveCamera>())
    {
        if (entity == editor || omega::entity_display_name(entity, components) != entry->desc.opening_camera)
            continue;
        const auto* pose = components.get<omega::Transform>(entity);
        const auto* camera = components.get<omega::PerspectiveCamera>(entity);
        auto* editor_pose = components.get_pending<omega::Transform>(editor);
        auto* editor_camera = components.get_pending<omega::PerspectiveCamera>(editor);
        if (!editor_pose)
            editor_pose = components.get<omega::Transform>(editor);
        if (!editor_camera)
            editor_camera = components.get<omega::PerspectiveCamera>(editor);
        if (pose && camera && editor_pose && editor_camera)
        {
            *editor_pose = *pose;
            const auto aspect = editor_camera->proj.aspect_ratio;
            *editor_camera = *camera;
            editor_camera->proj.aspect_ratio = aspect;
        }
        break;
    }
}

void EditorApplication::initialize_editor_pipeline()
{
    const auto& pipelines = m_engine.graphics().scene_pipelines().entries();
    if (pipelines.empty())
        throw std::runtime_error("No scene pipeline registered");

    const auto& runtime = m_engine.projects().active_project()->desc().runtime;
    const auto preferred =
        runtime && runtime->default_pipeline
            ? std::ranges::find(pipelines, *runtime->default_pipeline, &omega::ScenePipelineRegistry::Entry::id)
            : pipelines.end();
    install_editor_pipeline(preferred != pipelines.end() ? preferred->id : pipelines.front().id);
    bind_module_ui(true);
    m_editor->set_imgui_layer(m_imgui_layer);
}

void EditorApplication::bind_module_ui(bool active)
{
    PluginUiContext ui;
    auto* context = ImGui::GetCurrentContext();
    ImGui::GetAllocatorFunctions(&ui.allocate, &ui.release, &ui.user);
    if (active)
    {
        ui.imgui = context;
        ui.regular = fonts::regular();
        ui.medium = fonts::medium();
        ui.semibold = fonts::semibold();
    }

    for (const auto& module : m_modules)
    {
        if (module.bind_ui)
            module.bind_ui(ui);
    }
    ImGui::SetCurrentContext(context);
}

void EditorApplication::install_editor_pipeline(std::string id)
{
    auto& graphics = m_engine.graphics();

    auto& renderer = graphics.renderer();
    if (!save_pipeline_configuration())
        throw std::runtime_error("Save the current pipeline configuration before switching");

    const auto& configurations = m_engine.projects().active_project()->desc().pipeline_configurations;
    const auto saved = configurations.find(id);
    std::unique_ptr<omega::IScenePipeline> scene_pipeline;
    const bool switching_worlds = m_pipeline && m_pipeline_uses_prefab != m_editor->in_prefab_mode();
    const bool rebuilding = m_pipeline && id == m_editor->active_scene_pipeline();
    if (switching_worlds || rebuilding)
    {
        // Pipeline features are built with world references, so rebuild the active slot
        // using live settings when changing worlds or recreating dependent resources
        const auto configuration = m_pipeline->scene_configuration();
        scene_pipeline = configuration.is_null() ? graphics.scene_pipelines().create(id)
                                                 : graphics.scene_pipelines().create(id, configuration);
    }
    else if (saved != configurations.end())
    {
        try
        {
            scene_pipeline = graphics.scene_pipelines().create(id, saved->second);
        }
        catch (const std::exception& error)
        {
            std::cerr << "Could not load configuration for " << id << ": " << error.what() << '\n';
        }
    }
    if (!scene_pipeline)
        scene_pipeline = graphics.scene_pipelines().create(id);

    const auto world = m_editor->editing_world();
    const auto camera = m_editor->camera_viewport().render_camera();
    EditorPipelineDesc desc{.scene = {.camera = camera.entity,
                                      .camera_type = camera.type,
                                      .entities = world.entities,
                                      .components = world.components,
                                      .events = world.events,
                                      .transforms = world.transforms,
                                      .cameras = world.cameras,
                                      .graphics = graphics,
                                      .scene = &m_scene.scene()},
                            .scene_pipeline = std::move(scene_pipeline),
                            .imgui_layer = m_imgui_layer,
                            .platform = m_engine.platform(),
                            .highlight_draw_list = m_editor->highlight_draw_list(),
                            .highlight_settings = m_editor->highlight_settings(),
                            .modules = m_modules};

    if (renderer.has_active_pipeline())
    {
        // Requests are handled outside a frame. Finish all previous submissions
        // before any graph, feature, or framebuffer is destroyed
        m_engine.wait();
        m_pipeline = &renderer.replace_active_pipeline<EditorPipeline>(desc);
    }
    else
    {
        const auto index = renderer.pipeline_count();
        auto& pipeline = renderer.create_pipeline<EditorPipeline>();
        renderer.set_active_pipeline(index);
        renderer.setup<EditorPipeline>(desc);
        renderer.compile();
        m_pipeline = &pipeline;
    }

    // Rebind the panel only after a successful installation. Keep the existing
    // ImGui layer, thumbnail caches, editor state, and preview renderer alive
    m_pipeline_uses_prefab = m_editor->in_prefab_mode();
    m_editor->set_pipeline(*m_pipeline);
    m_editor->set_active_scene_pipeline(std::move(id));
    m_saved_pipeline_revision = m_scene.pipeline_configuration_revision();
    m_attempted_pipeline_revision = m_saved_pipeline_revision;
}

void EditorApplication::apply_scene_pipeline_request()
{
    auto requested = m_editor->take_scene_pipeline_request();
    if (!requested || *requested == m_editor->active_scene_pipeline())
    {
        if (!m_pipeline || m_pipeline_uses_prefab)
            return;

        bool rebuild = false;
        for (const auto& feature : m_pipeline->features())
            if (feature && feature->take_pipeline_rebuild_request())
                rebuild = true;
        if (!rebuild)
            return;

        requested = std::string(m_editor->active_scene_pipeline());
    }

    try
    {
        install_editor_pipeline(*requested);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Failed to switch scene pipeline to " << *requested << ": " << error.what() << '\n';
    }
}

// ============================================================
// Splash -> Editor transition
// ============================================================
void EditorApplication::transition_to_editor()
{
    // Prevent any additional splash frames, including
    // if initialization throws during the transition
    m_splash_active = false;

    auto& window = m_engine.platform().window();

    auto& graphics = m_engine.graphics();

    auto& renderer = graphics.renderer();

    // Complete all outstanding rendering operations
    m_engine.wait();

    // Release splash image resources before shutting
    // down the ImGui renderer backend
    m_splash.shutdown();

    m_imgui_layer.shutdown();

    // Release the splash pipeline and its swapchain
    // framebuffers before recreating the swapchain
    renderer.clear_pipelines();

    // Hide the window while changing its native chrome
    // and recreating rendering resources
    window.hide();

    const auto* project = m_engine.projects().active_project();
    const std::string title = project ? project->desc().name + " - Omega Editor" : "Omega Editor";

    window.configure({.width = 1280,
                      .height = 720,

                      .title = title,

                      .resizable = true,
                      .decorated = true,
                      .floating = false,

                      .custom_title_bar = true});

    window.center();

    window.poll_events();

    if (window.width() == 0 || window.height() == 0)
    {
        throw std::runtime_error("Invalid editor window dimensions");
    }

    // Recreate the swapchain at the final resolution
    // No rendering pipeline is currently active
    graphics.recreate_swapchain(window.width(), window.height());

    // Create the actual editor rendering pipeline
    initialize_editor_pipeline();
}

// ============================================================
// Editor rendering loop
// ============================================================
std::optional<EditorSessionRequest> EditorApplication::run_editor()
{
    using Clock = std::chrono::steady_clock;

    auto previous_frame_time = Clock::now();
    std::optional<ProjectLauncher> switcher;
    std::optional<ProjectMenuRequest> menu_request;
    bool opening_switcher = false;
    bool opening_project_settings = false;
    ModuleLocks settings_locks;
    std::optional<ProjectSettingsDraft> settings_draft;
    std::optional<omega::ProjectRuntimeConfig> settings_request;
    std::optional<EditorSessionRequest> restart;

    struct NewScene
    {
    };
    struct OpenScene
    {
        std::filesystem::path path;
    };
    struct Exit
    {
    };
    using Navigation = std::variant<NewScene, OpenScene, ProjectMenuRequest, Exit, omega::ProjectRuntimeConfig>;

    SceneDialog scene_dialog;
    std::optional<Navigation> pending;
    bool save_assets_with_scene = false;
    bool pending_scene_dirty = false;
    bool pending_assets_dirty = false;
    bool assets_dirty = false;
    Clock::time_point next_assets_check{};
    const auto save_assets = [&]
    {
        m_engine.project_assets().save();
        assets_dirty = false;
        next_assets_check = {};
    };
    std::optional<std::variant<NewScene, OpenScene>> transition;
    std::optional<SceneDialogResult> dialog_result;
    std::optional<SceneMenuAction> scene_request;
    std::optional<ProjectMenuRequest> project_request;
    bool close_requested = false;
    bool exiting = false;

    const auto perform = [&](Navigation navigation)
    {
        std::visit(
            [&](auto&& action)
            {
                using T = std::decay_t<decltype(action)>;
                if constexpr (std::is_same_v<T, NewScene> || std::is_same_v<T, OpenScene>)
                    transition = std::move(action);
                else if constexpr (std::is_same_v<T, ProjectMenuRequest>)
                {
                    menu_request = std::move(action);
                    switcher.emplace(default_project_directory(), m_recent_projects, m_scene_templates, m_catalog);
                    opening_switcher = true;
                }
                else if constexpr (std::is_same_v<T, Exit>)
                    exiting = true;
                else if constexpr (std::is_same_v<T, omega::ProjectRuntimeConfig>)
                {
                    auto& projects = m_engine.projects();
                    const auto modules = resolve_project_modules(action, m_catalog);
                    const auto templates = make_scene_templates(modules);
                    initial_scene_template(projects.active_project()->desc(), templates);
                    std::vector<ModuleTypes> removed;
                    for (const auto& types : m_module_types)
                    {
                        if (std::ranges::none_of(modules, [&](const EditorModule& module)
                                                 { return module.runtime.id == types.id; }))
                            removed.push_back(types);
                    }
                    const auto used =
                        find_used_modules(removed, m_engine.components(), m_scene, m_engine.project_assets().registry(),
                                          m_engine.prefabs(), *projects.active_project());
                    if (!used.empty())
                        throw std::runtime_error("Cannot disable " + used.begin()->first + ". " + used.begin()->second);

                    projects.save_runtime_configuration(std::move(action));
                    restart = EditorSessionRequest{projects.active_project()->manifest_path()};
                }
            },
            std::move(navigation));
    };

    const auto navigate = [&](Navigation navigation)
    {
        const bool leaving_project = std::holds_alternative<ProjectMenuRequest>(navigation) ||
                                     std::holds_alternative<Exit>(navigation) ||
                                     std::holds_alternative<omega::ProjectRuntimeConfig>(navigation);
        pending_scene_dirty = m_scene.is_dirty();
        pending_assets_dirty = leaving_project;
        if (leaving_project)
        {
            try
            {
                pending_assets_dirty = m_engine.project_assets().has_changes();
            }
            catch (const std::exception&)
            {
            }
        }
        if (pending_scene_dirty || pending_assets_dirty)
        {
            pending = std::move(navigation);
            scene_dialog.confirm_changes(m_scene.path() ? omega::path_to_utf8(m_scene.path()->stem()) : "Untitled",
                                         pending_scene_dirty, pending_assets_dirty);
        }
        else
            perform(std::move(navigation));
    };

    const auto save_as = [&]
    {
        scene_dialog.save_as(m_scene.path() ? omega::path_to_utf8(m_scene.path()->stem()) : "Untitled");
    };

    const auto finish_navigation = [&]
    {
        if (auto request = std::exchange(pending, std::nullopt))
            perform(std::move(*request));
    };

    const auto show_error = [&](const std::exception& error)
    {
        pending.reset();
        save_assets_with_scene = false;
        scene_dialog.show_error(error.what());
    };

    while (!exiting)
    {
        // A minimized window needs restoring in order to display the confirmation
        if (m_engine.should_close())
        {
            m_engine.platform().window().cancel_close();
            if (!scene_dialog.active() && !switcher && !settings_draft)
            {
                close_requested = true;
                auto& window = m_engine.platform().window();
                if (window.width() == 0 || window.height() == 0)
                    window.restore();
            }
        }

        // Process requests from the previous UI frame before acquiring another
        // swapchain image or starting an ImGui frame
        m_editor->update_editing_world();
        m_editor->process_mode_request([this](std::string pipeline) { install_editor_pipeline(std::move(pipeline)); });
        apply_scene_pipeline_request();

        if (!m_engine.start_frame())
            continue;

        const auto current_frame_time = Clock::now();

        const float delta_time = std::chrono::duration<float>(current_frame_time - previous_frame_time).count();

        previous_frame_time = current_frame_time;

        // Queue history and hierarchy deletion before ECS and graphics consume the frame
        m_scene.replay_requested_history();
        m_editor->apply_pending_hierarchy_delete();
        m_engine.update();

        if (m_engine.should_close())
        {
            m_engine.platform().window().cancel_close();
            if (m_editor->in_prefab_mode())
                m_editor->request_scene_mode();
            else if (!scene_dialog.active() && !switcher && !settings_draft)
                close_requested = true;
        }

        // Requests from the previous UI frame see committed ECS changes
        try
        {
            m_scene.complete_scene_action();
            finish_scene_open();
            if (close_requested && !scene_dialog.active() && !switcher && !settings_draft)
                navigate(Exit{});
            else if (dialog_result)
            {
                switch (dialog_result->action)
                {
                case SceneDialogAction::Cancel:
                    save_assets_with_scene = false;
                    pending.reset();
                    break;
                case SceneDialogAction::Open:
                    if (m_scene.path() != dialog_result->path)
                        navigate(OpenScene{dialog_result->path});
                    break;
                case SceneDialogAction::SaveAs:
                {
                    const auto* project = m_engine.projects().active_project();
                    if (std::filesystem::exists(project->resolve_scene_path(dialog_result->path)))
                        throw std::runtime_error(
                            "A scene with that name already exists. Use Save Scene to overwrite the current scene.");

                    save_scene(dialog_result->path);
                    if (std::exchange(save_assets_with_scene, false))
                        save_assets();
                    finish_navigation();
                    break;
                }
                case SceneDialogAction::SaveChanges:
                    save_assets_with_scene = pending_assets_dirty;
                    if (!pending_scene_dirty)
                    {
                        if (std::exchange(save_assets_with_scene, false))
                            save_assets();
                        finish_navigation();
                    }
                    else if (m_scene.path())
                    {
                        save_scene(*m_scene.path());
                        if (std::exchange(save_assets_with_scene, false))
                            save_assets();
                        finish_navigation();
                    }
                    else
                        save_as();
                    break;
                case SceneDialogAction::DiscardChanges:
                    finish_navigation();
                    break;
                }
            }
            else if (!scene_dialog.active() && !switcher && !settings_draft && !close_requested)
            {
                if (settings_request)
                    navigate(std::move(*std::exchange(settings_request, std::nullopt)));
                else if (project_request && project_request->action == ProjectMenuAction::Settings)
                {
                    const auto& project = *m_engine.projects().active_project();
                    try
                    {
                        settings_locks =
                            find_used_modules(m_module_types, m_engine.components(), m_scene,
                                              m_engine.project_assets().registry(), m_engine.prefabs(), project);
                    }
                    catch (const std::exception& error)
                    {
                        settings_locks.clear();
                        const std::string reason = std::string("Could not verify project usage. ") + error.what();
                        for (const auto& module : m_module_types)
                            settings_locks.emplace(module.id, reason);
                    }
                    const auto preferences = m_editor->preferences();
                    settings_draft = ProjectSettingsDraft{
                        project.desc().runtime.value_or(omega::ProjectRuntimeConfig{}), preferences.asset_budget};
                    opening_project_settings = true;
                }
                else if (project_request)
                    navigate(std::move(*project_request));
                else if (const auto path = m_editor->take_browser_scene_request(); path && !m_editor->in_prefab_mode())
                {
                    if (m_scene.path() != path)
                        navigate(OpenScene{*path});
                }
                else if (scene_request)
                {
                    switch (*scene_request)
                    {
                    case SceneMenuAction::NewScene:
                        navigate(NewScene{});
                        break;
                    case SceneMenuAction::OpenScene:
                        scene_dialog.open_scene(m_engine.projects().active_project()->root_directory());
                        break;
                    case SceneMenuAction::SaveScene:
                        if (m_scene.path())
                            save_scene(*m_scene.path());
                        else
                            save_as();
                        break;
                    case SceneMenuAction::SaveAssets:
                        save_assets();
                        break;
                    case SceneMenuAction::SaveAll:
                        if (m_scene.path())
                        {
                            save_scene(*m_scene.path());
                            save_assets();
                        }
                        else
                        {
                            save_assets_with_scene = true;
                            save_as();
                        }
                        break;
                    case SceneMenuAction::SaveSceneAs:
                        save_as();
                        break;
                    }
                }
            }
        }
        catch (const std::exception& error)
        {
            show_error(error);
        }

        close_requested = false;
        dialog_result.reset();
        scene_request.reset();
        project_request.reset();

        auto& recording = m_editor->recording_panel();
        bool capture_frame = false;
        bool capture_thumbnail = false;
        VideoExtent thumbnail_viewport{};
        VideoPixelFormat thumbnail_format{};
        {
            omega::ScopedCpuTimer timer(m_engine.performance(), "Editor");

            ImGui::GetIO().MouseDrawCursor = recording.capture_cursor();
            m_imgui_layer.begin_frame();
            recording.update_live_recording();

            ImGuizmo::BeginFrame();

            const auto scene_name = m_scene.path() ? omega::path_to_utf8(m_scene.path()->stem()) : "Untitled";
            const bool input_blocked = switcher.has_value() || settings_draft.has_value() || scene_dialog.active() ||
                                       transition.has_value() || exiting || restart.has_value();
            if (!input_blocked && Clock::now() >= next_assets_check)
            {
                try
                {
                    assets_dirty = m_engine.project_assets().has_changes();
                }
                catch (const std::exception&)
                {
                    assets_dirty = true;
                }
                next_assets_check = Clock::now() + std::chrono::milliseconds(500);
            }
            m_editor->render(m_recent_projects, scene_name, m_scene.is_dirty(), assets_dirty, input_blocked);

            if (scene_dialog.active())
                dialog_result = scene_dialog.render();

            if (switcher &&
                !switcher->render_editor_dialog(*menu_request, oplatform::file_dialogs_supported(), opening_switcher))
            {
                switcher.reset();
                menu_request.reset();
            }

            opening_switcher = false;

            if (opening_project_settings)
            {
                ImGui::OpenPopup("Project Settings");
                opening_project_settings = false;
            }
            if (settings_draft)
            {
                const auto current_runtime =
                    m_engine.projects().active_project()->desc().runtime.value_or(omega::ProjectRuntimeConfig{});
                if (draw_project_settings(settings_draft, m_catalog, settings_locks, *m_editor, current_runtime))
                {
                    auto draft = std::move(*std::exchange(settings_draft, std::nullopt));
                    try
                    {
                        if (m_engine.projects().active_project()->desc().asset_budget)
                            m_engine.projects().save_asset_budget(
                                EditorSettingsSerializer::write_budget(draft.asset_budget));
                    }
                    catch (const std::exception& error)
                    {
                        show_error(error);
                        settings_draft = std::move(draft);
                        opening_project_settings = true;
                    }
                    if (!settings_draft)
                    {
                        m_editor->apply_asset_settings(draft.asset_budget);
                        save_workspace_preferences();
                        if (draft.runtime != current_runtime)
                            settings_request = std::move(draft.runtime);
                    }
                }
            }

            const auto camera = m_editor->camera_viewport().render_camera();
            capture_frame = recording.prepare_export_frame(*m_pipeline);
            m_pipeline->update(
                {camera.entity, camera.type, capture_frame ? recording.export_frame_delta(delta_time) : delta_time});

            m_imgui_layer.end_frame();

            const ViewportRect& rect = m_editor->camera_viewport().rect();

            const omega::RenderRegion region{static_cast<uint32_t>(rect.position.x),
                                             static_cast<uint32_t>(rect.position.y),

                                             static_cast<uint32_t>(rect.size.x), static_cast<uint32_t>(rect.size.y)};

            m_pipeline->set_viewport(region);

            if (m_thumbnail_pending && !m_pipeline_uses_prefab && region.width && region.height)
            {
                m_thumbnail_pending = false;
                try
                {
                    thumbnail_format = m_pipeline->recording_format(m_engine.graphics(), RecordingSource::Scene);
                    m_pipeline->request_thumbnail(m_engine.graphics());
                    thumbnail_viewport = {region.width, region.height};
                    capture_thumbnail = true;
                }
                catch (const std::exception& error)
                {
                    std::cerr << "Could not capture project thumbnail: " << error.what() << '\n';
                }
            }
        }

        m_editor->render_previews();

        m_editor->update_texture_thumbnails();

        m_engine.render();

        if (capture_frame)
            recording.finish_export_frame(*m_pipeline);

        // Finish before the frame index advances or navigation replaces the scene
        if (capture_thumbnail)
        {
            try
            {
                auto& graphics = m_engine.graphics();
                auto buffer = m_pipeline->take_thumbnail(graphics);
                const auto* pixels = static_cast<const unsigned char*>(buffer->map_coherent());
                if (!pixels)
                    throw std::runtime_error("Could not map project thumbnail");

                project_thumbnail::save(m_engine.projects().active_project()->editor_directory(),
                                        {pixels, static_cast<std::size_t>(buffer->size())},
                                        m_pipeline->recording_extent(graphics, RecordingSource::Scene),
                                        thumbnail_viewport, thumbnail_format);
            }
            catch (const std::exception& error)
            {
                std::cerr << "Could not save project thumbnail: " << error.what() << '\n';
            }
        }

        m_engine.end_frame();

        if (!ImGui::IsAnyItemActive() && m_scene.pipeline_configuration_revision() != m_attempted_pipeline_revision)
            save_pipeline_configuration();

        scene_request = m_editor->take_scene_request();
        project_request = m_editor->take_project_request();

        // Queue scene replacement only after submitting the previous scene
        // The next normal update commits its creation and removal events
        if (auto requested = std::exchange(transition, std::nullopt))
        {
            // A hidden viewport may have deferred capture. Never capture the incoming scene for that save
            m_thumbnail_pending = false;
            try
            {
                std::visit(
                    [&](auto&& action)
                    {
                        using T = std::decay_t<decltype(action)>;
                        if constexpr (std::is_same_v<T, NewScene>)
                            new_scene();
                        else
                            open_scene(action.path);
                    },
                    std::move(*requested));
            }
            catch (const std::exception& error)
            {
                show_error(error);
            }
        }

        if (restart)
            return restart;
        if (exiting)
            break;

        // Validate or create the destination without changing the current project
        if (switcher)
        {
            if (const auto request = switcher->take_request())
            {
                if (request->action == ProjectLauncherAction::ReturnToLauncher)
                    return EditorSessionRequest{};

                omega::ProjectSystem candidate;

                if (apply_launcher_request(*switcher, *request, candidate))
                {
                    const auto& manifest = candidate.active_project()->manifest_path();
                    const auto& current = m_engine.projects().active_project()->manifest_path();
                    std::error_code error;

                    if (manifest == current || std::filesystem::equivalent(manifest, current, error))
                    {
                        switcher->set_error("This project is already open.");
                    }
                    else
                    {
                        // Return only after the frame is complete; main owns the session lifetime
                        return EditorSessionRequest{manifest};
                    }
                }
            }
        }
    }

    return std::nullopt;
}

} // namespace omega_editor
