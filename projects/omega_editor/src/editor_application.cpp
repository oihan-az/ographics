#include <omega_editor/editor_application.hpp>

#include <omega_editor/editor.hpp>
#include <omega_editor/layout/title_bar.hpp>

#include <omega_editor/rendering/ui_only_pipeline.hpp>
#include <omega_editor/startup/project_launcher.hpp>
#include <omega_editor/startup/project_startup.hpp>
#include <omega_editor/settings/editor_settings_serializer.hpp>

#include <oplatform/file_dialog.hpp>
#include <oplatform/user_directories.hpp>
#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/rendering/wireframe_pipeline.hpp>

#include <omega/core/loading/loading_executor.hpp>

#include <omega/transform/transform.hpp>

#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>

#include <omega/atmosphere/atmosphere.hpp>

#include <omega/shadows/directional_shadow.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>

#include <omega/graphics/features/presentation/to_swapchain_feature.hpp>

#include <ImGuizmo.h>
#include <imgui.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <utility>

namespace omega_editor
{

// ============================================================
// Application lifetime
// ============================================================
EditorApplication::EditorApplication()
    : m_engine(make_engine_desc()),
      m_models(m_engine.entities(), m_engine.hierarchy(), m_engine.components(), m_engine.graphics(), m_importer),
      m_splash(m_engine.graphics(), m_imgui_layer),
      m_asset_directory(OMEGA_ASSET_DIR)
{
    auto& graphics = m_engine.graphics();
    if (ogfx::has_flag(graphics.device().enabled_features(), ogfx::DeviceFeature::NonSolidFill))
        graphics.scene_pipelines().register_pipeline<WireframePipeline>("wireframe", "Wireframe");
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

int EditorApplication::run()
{
    load_editor_configuration();

    if (const auto manifest = startup_project(m_editor_settings, m_recent_projects))
    {
        try
        {
            open_project(*manifest);
        }
        catch (const std::exception& error)
        {
            m_startup_error += std::string("Could not reopen the last project: ") + error.what() + '\n';
        }
    }
    else if (m_editor_settings.startup_mode == StartupMode::OpenLastProject && m_recent_projects.last_opened())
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
            return EXIT_SUCCESS;
        }

        configure_startup_window({.width = 720,
                                  .height = 405,
                                  .title = "Omega Engine",
                                  .resizable = false,
                                  .decorated = false,
                                  .floating = true,
                                  .custom_title_bar = false});
    }

    initialize_splash();

    if (!run_loading())
    {
        m_engine.wait();
        return EXIT_SUCCESS;
    }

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

    run_editor();

    m_engine.wait();

    return EXIT_SUCCESS;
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

void EditorApplication::save_recent_projects()
{
    if (!m_storage_paths || !m_recent_projects_writable)
        throw std::runtime_error("Recent projects were not loaded safely; the existing file has been preserved");

    m_recent_projects.save(m_storage_paths->recent_projects_file());
}

// ============================================================
// Project launcher
// ============================================================
void EditorApplication::open_project(const std::filesystem::path& manifest_path)
{
    auto& projects = m_engine.projects();
    const auto& project = projects.open(manifest_path);

    try
    {
        m_scene_template = initial_scene_template(project.desc());
    }
    catch (...)
    {
        projects.close();
        m_scene_template = nullptr;
        throw;
    }
}

bool EditorApplication::run_project_launcher()
{
    using namespace std::chrono_literals;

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

    ProjectLauncher launcher(default_directory, m_recent_projects);
    const TitleBar title_bar;
    launcher.set_error(m_startup_error);

    while (!m_engine.should_close())
    {
        if (!m_engine.start_frame())
        {
            std::this_thread::sleep_for(8ms);
            continue;
        }

        m_imgui_layer.begin_frame();
        const float title_bar_height = title_bar.render(m_engine.platform().window(), "Omega Editor", false);
        launcher.render(m_editor_settings, m_recent_projects, oplatform::file_dialogs_supported(), title_bar_height);
        m_imgui_layer.end_frame();

        m_engine.render();
        m_engine.end_frame();

        // Handle file dialogs, project I/O, and settings writes outside rendering frames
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

        if (m_engine.should_close())
            return false;

        if (const auto request = launcher.take_request())
        {
            if (apply_launcher_request(launcher, *request))
                return true;
        }

        std::this_thread::sleep_for(8ms);
    }

    return false;
}

bool EditorApplication::apply_launcher_request(ProjectLauncher& launcher, const ProjectLauncherRequest& request)
{
    try
    {
        switch (request.action)
        {
        case ProjectLauncherAction::OpenProject:
            open_project(request.path);
            return true;

        case ProjectLauncherAction::CreateProject:
        {
            const auto* scene_template = find_scene_template(request.template_id.value_or(SceneTemplateId::Basic));
            if (!scene_template)
                throw std::invalid_argument("Unknown initial scene template");

            const auto& project = m_engine.projects().create({
                .name = request.name,
                .location = request.path,
                .initial_scene_template = std::string(scene_template->key),
            });
            m_scene_template = scene_template;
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

    if (m_scene_template && !m_scene_template->model_asset.empty())
    {
        const auto model_path = m_asset_directory / m_scene_template->model_asset;

        sequence.add_stage({.name = "Importing template scene assets...",
                            .weight = 6.0f,
                            .thread = omega::LoadingThread::Worker,
                            .execute = [this, model_path](omega::LoadingContext& context)
                            {
                                prepare_initial_scene(context, model_path);
                            }});
    }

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
}

// ============================================================
// Scene preparation
// ============================================================
void EditorApplication::prepare_initial_scene(omega::LoadingContext& context, const std::filesystem::path& model_path)
{
    context.set_status("Importing scene geometry and textures...");

    omega::ImportedModel imported = m_importer.import(model_path);

    context.check_cancellation();

    context.set_progress(0.65f);

    context.set_status("Preparing processed assets...");

    context.set_indeterminate(true);

    m_prepared_model.emplace(m_models.prepare(std::move(imported)));

    context.check_cancellation();

    context.set_progress(1.0f);
}

// ============================================================
// Scene creation
// ============================================================
void EditorApplication::create_initial_scene()
{
    const auto* project = m_engine.projects().active_project();
    if (project && project->desc().startup_scene)
        std::cerr << "Startup scene loading is not implemented. Opening with a default scene.\n";

    if (m_scene_template && !m_scene_template->model_asset.empty())
    {
        if (!m_prepared_model)
        {
            throw std::logic_error("Initial scene has not been prepared");
        }

        const omega::ModelHandle model = m_models.register_model(std::move(*m_prepared_model));

        m_prepared_model.reset();

        omega::Entity root;

        if (!m_models.instantiate(model, root))
        {
            throw std::runtime_error("Failed to instantiate initial scene");
        }
    }

    create_scene_lights();

    if (m_scene_template && m_scene_template->id == SceneTemplateId::Sponza)
        create_sponza_lights();
}

void EditorApplication::create_scene_lights()
{
    auto& entities = m_engine.entities();

    auto& components = m_engine.components();

    // Directional light
    m_directional_light = entities.create_entity();

    {
        omega::Transform transform;

        transform.rotation = omega::Quaternion{0.70710678f, -0.70710678f, 0.0f, 0.0f};

        components.add(m_directional_light, transform);

        omega::DirectionalLight light;

        light.color = {0.9f, 0.85f, 0.8f};
        light.intensity = 2.0f;

        components.add(m_directional_light, light);

        components.add(m_directional_light, omega::Atmosphere{});

        components.add(m_directional_light, omega::DirectionalShadow{});
    }
}

void EditorApplication::create_sponza_lights()
{
    auto& entities = m_engine.entities();

    auto& components = m_engine.components();

    // Point light
    const omega::Entity point_light = entities.create_entity();

    {
        omega::Transform transform;

        transform.position = {6.0f, 1.0f, 0.0f};

        components.add(point_light, transform);

        omega::PointLight light;

        light.color = {1.0f, 0.2f, 0.2f};
        light.intensity = 5.0f;
        light.range = 8.0f;

        components.add(point_light, light);

        components.add(point_light, omega::PointShadow{});
    }

    // Spot light
    const omega::Entity spot_light = entities.create_entity();

    {
        omega::Transform transform;

        transform.position = {5.0f, 1.4f, 0.0f};

        transform.rotation = omega::Quaternion{1.0f, 0.0f, 0.0f, 0.0f};

        components.add(spot_light, transform);

        omega::SpotLight light;

        light.color = {0.2f, 1.0f, 0.2f};

        light.intensity = 30.0f;
        light.range = 6.0f;

        light.inner_angle = omega::radians(20.0f);
        light.outer_angle = omega::radians(35.0f);

        components.add(spot_light, light);

        components.add(spot_light, omega::SpotShadow{});
    }
}

// ============================================================
// Editor initialization
// ============================================================
void EditorApplication::initialize_editor()
{
    m_editor = std::make_unique<Editor>(m_engine, m_models);

    m_editor->initialize();
}

void EditorApplication::initialize_editor_pipeline()
{
    install_editor_pipeline(std::string(omega::PBR_SCENE_PIPELINE_ID));
    m_editor->set_imgui_layer(m_imgui_layer);
}

void EditorApplication::install_editor_pipeline(std::string id)
{
    auto& graphics = m_engine.graphics();

    auto& renderer = graphics.renderer();

    EditorPipelineDesc desc{.scene = {.camera = m_editor->camera_viewport().camera().entity,
                                      .camera_type = m_editor->camera_viewport().camera().type,
                                      .atmosphere = m_directional_light,
                                      .components = m_engine.components(),
                                      .events = m_engine.events(),
                                      .transforms = m_engine.transforms(),
                                      .cameras = m_engine.cameras(),
                                      .graphics = graphics},
                            .scene_pipeline = graphics.scene_pipelines().create(id),
                            .imgui_layer = m_imgui_layer,
                            .platform = m_engine.platform(),
                            .highlight_draw_list = m_editor->highlight_draw_list(),
                            .highlight_settings = m_editor->highlight_settings()};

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
    m_editor->set_pipeline(*m_pipeline);
    m_editor->set_active_scene_pipeline(std::move(id));
}

void EditorApplication::apply_scene_pipeline_request()
{
    auto requested = m_editor->take_scene_pipeline_request();
    if (!requested || *requested == m_editor->active_scene_pipeline())
        return;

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
void EditorApplication::run_editor()
{
    using Clock = std::chrono::steady_clock;

    auto previous_frame_time = Clock::now();

    while (!m_engine.should_close())
    {
        // Process requests from the previous UI frame before acquiring another
        // swapchain image or starting an ImGui frame
        apply_scene_pipeline_request();

        if (!m_engine.start_frame())
            continue;

        const auto current_frame_time = Clock::now();

        const float delta_time = std::chrono::duration<float>(current_frame_time - previous_frame_time).count();

        previous_frame_time = current_frame_time;

        m_engine.update();

        {
            omega::ScopedCpuTimer timer(m_engine.performance(), "Editor");

            m_imgui_layer.begin_frame();

            ImGuizmo::BeginFrame();

            m_editor->render();

            const auto& camera = m_editor->camera_viewport().camera();
            m_pipeline->update({camera.entity, camera.type, delta_time});

            m_imgui_layer.end_frame();

            const ViewportRect& rect = m_editor->camera_viewport().rect();

            const omega::RenderRegion region{static_cast<uint32_t>(rect.position.x),
                                             static_cast<uint32_t>(rect.position.y),

                                             static_cast<uint32_t>(rect.size.x), static_cast<uint32_t>(rect.size.y)};

            m_pipeline->set_viewport(region);
        }

        m_editor->render_previews();

        m_editor->update_texture_thumbnails();

        m_engine.render();

        m_engine.end_frame();
    }
}

} // namespace omega_editor
