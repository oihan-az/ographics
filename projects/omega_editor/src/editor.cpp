#include <omega_editor/editor.hpp>
#include <omega_editor/asset_authoring/register_asset_authoring.hpp>

#include <omega_editor/component_editor/register_component_editors.hpp>
#include <omega_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/material_editor/register_material_editors.hpp>
#include <omega_editor/ui/imgui_layer.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/name/entity_name.hpp>

#include <omega/engine/engine.hpp>
#include <omega/transform/transform.hpp>
#include <omega/camera/camera.hpp>
#include <omega/model/model_system.hpp>

#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

#include <omega_editor/component_highlight/register_component_highlights.hpp>
#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_editor/ui/visualization_colors.hpp>

#include <omega_editor/rendering/asset_consumer.hpp>

#include <ogfx/command_pool.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/fence.hpp>

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace omega_editor
{

Editor::Editor(omega::Engine& engine, omega::ModelSystem& models)
    : m_engine(engine),
      m_models(models),
      m_preview_renderer(engine.graphics().physical_device(), engine.graphics().device(),
                         engine.graphics().resource_allocator()),
      m_camera_viewport(engine.components()),
      m_viewport_toolbar(engine.components(), m_camera_entity)
{
}

Editor::~Editor()
{
    m_engine.graphics().wait();

    if (m_rendered_thumbnails && m_preview_pipeline)
        m_rendered_thumbnails->clear(*m_preview_pipeline);
    m_rendered_thumbnails.reset();
    m_texture_thumbnails.reset();
}

void Editor::initialize()
{
    create_editor_camera();

    register_component_editors(m_component_editors);
    register_render_feature_editors(m_render_feature_editors, m_engine.components());
    register_material_editors(m_material_editors);
    register_component_highlights(m_component_highlights);

    // Hierarchy
    m_hierarchy_panel.set_content(m_hierarchy_content);

    // Properties
    m_properties_panel.add_content(m_inspector_content);
    m_properties_panel.add_content(m_performance_content);
    m_properties_panel.add_content(m_asset_settings_content);
    m_properties_panel.add_content(m_render_features_content);

    // Assets
    m_assets_panel.add_content(m_mesh_assets_content);
    m_assets_panel.add_content(m_texture_assets_content);
    m_assets_panel.add_content(m_material_assets_content);
    m_assets_panel.add_content(m_model_assets_content);

    register_asset_authoring(m_asset_authoring, m_engine);
    // Project asset authoring; internal renderer assets remain read-only here
    const auto asset_id = [](const widgets::AssetBrowserKey& key)
    {
        return omega::AssetId{key.type, key.index, key.generation};
    };
    const auto can_edit = [this, asset_id](const widgets::AssetBrowserKey& key)
    {
        return m_engine.project_assets().registry().find_id(asset_id(key)) != nullptr;
    };
    const auto rename = [this, asset_id](const widgets::AssetBrowserKey& key, std::string name)
    {
        m_engine.project_assets().rename(asset_id(key), std::move(name), m_models);
    };
    m_mesh_assets_content.set_asset_actions(can_edit, rename);
    m_texture_assets_content.set_asset_actions(can_edit, rename);
    m_model_assets_content.set_asset_actions(can_edit, rename);
    m_material_assets_content.set_asset_actions(can_edit, rename,
                                                [this, asset_id](const widgets::AssetBrowserKey& key)
                                                {
                                                    const auto id = m_asset_authoring.duplicate(asset_id(key));
                                                    return widgets::AssetBrowserKey{id.type, id.index, id.generation};
                                                });
    for (const auto& [type, entry] : m_asset_authoring.entries())
        if (entry.create)
            m_material_assets_content.add_create_action(entry.name,
                                                        [create = entry.create]
                                                        {
                                                            const auto id = create();
                                                            return widgets::AssetBrowserKey{id.type, id.index,
                                                                                            id.generation};
                                                        });

    // Thumbnail providers
    const auto mesh_thumbnail = [this](omega::MeshHandle handle)
    {
        return m_mesh_assets_content.get_thumbnail(handle, true);
    };

    const auto texture_thumbnail = [this](omega::TextureHandle handle)
    {
        return m_texture_assets_content.get_thumbnail(handle);
    };

    const auto material_thumbnail = [this](const widgets::AssetBrowserKey& key)
    {
        return m_material_assets_content.get_thumbnail(key, true);
    };

    // Navigation
    const auto select_mesh = [this](omega::MeshHandle handle)
    {
        if (!m_mesh_assets_content.select(handle))
            return;

        m_assets_panel.select_content(m_mesh_assets_content);
        m_properties_panel.select_content(m_inspector_content);
    };

    const auto select_texture = [this](omega::TextureHandle handle)
    {
        if (!m_texture_assets_content.select(handle))
            return;

        m_assets_panel.select_content(m_texture_assets_content);
        m_properties_panel.select_content(m_inspector_content);
    };

    const auto select_material = [this](const widgets::AssetBrowserKey& key)
    {
        if (!m_material_assets_content.select(key))
            return;

        m_assets_panel.select_content(m_material_assets_content);

        m_properties_panel.select_content(m_inspector_content);
    };

    // Shared material editor context
    MaterialEditorContext material_context{.assets = m_engine.graphics().assets(),
                                           .editors = m_material_editors,
                                           .select_material = select_material,
                                           .texture_thumbnail = texture_thumbnail,
                                           .select_texture = select_texture,
                                           .material_thumbnail = material_thumbnail};

    // Material inspector
    m_material_inspector.set_context(material_context);

    // Entity inspector
    m_entity_inspector.set_context({.materials = std::move(material_context),

                                    .meshes = {.assets = m_engine.graphics().assets(),
                                               .mesh_thumbnail = mesh_thumbnail,
                                               .select_mesh = select_mesh}});

    initialize_preview_renderer();
    initialize_mesh_preview_material();
}

void Editor::initialize_preview_renderer()
{
    auto& graphics = m_engine.graphics();
    auto& device = graphics.device();

    // Frame resources
    m_preview_frames.resize(graphics.max_frames_in_flight());
    for (PreviewFrame& frame : m_preview_frames)
    {
        ogfx::CommandPoolDesc pool_desc{};
        pool_desc.transient = false;
        pool_desc.resettable = true;

        frame.command_pool =
            std::make_unique<ogfx::CommandPool>(device, device.queue(ogfx::QueueType::Graphics), pool_desc);
        frame.command_buffer = std::make_unique<ogfx::CommandBuffer>(*frame.command_pool);
    }

    // Preview pipeline
    m_preview_pipeline = &m_preview_renderer.create_pipeline<PreviewPipeline>();
    m_preview_renderer.set_active_pipeline(0);

    PreviewPipelineDesc desc{m_engine.graphics()};
    m_preview_renderer.setup<PreviewPipeline>(desc);
    m_preview_renderer.compile();
}

void Editor::initialize_mesh_preview_material()
{
    auto& materials = m_engine.graphics().assets();

    omega::OpaqueMaterial opaque{};

    opaque.base_color_factor = {0.65f, 0.65f, 0.65f, 1.0f};

    m_mesh_preview_opaque = materials.create(opaque, {"Mesh preview opaque", omega::ResidencyPolicy::Pinned});

    omega::PbrOpaqueMaterial material{};

    material.opaque_material = m_mesh_preview_opaque;

    material.metallic_factor = 0.0f;

    material.roughness_factor = 0.65f;

    m_mesh_preview_material = materials.create(material, {"Mesh preview material", omega::ResidencyPolicy::Pinned});
}

void Editor::begin_preview_frame()
{
    const uint32_t frame_index = m_engine.graphics().current_frame();
    PreviewFrame& frame = m_preview_frames.at(frame_index);

    m_engine.graphics().submissions().wait(frame.in_flight);

    if (m_texture_thumbnails)
        m_texture_thumbnails->begin_frame(frame_index);
    if (m_rendered_thumbnails)
        m_rendered_thumbnails->begin_frame(frame_index);
}

void Editor::validate_selection()
{
    const Selection& selection = m_selection.get();

    if (const auto* entity = std::get_if<omega::Entity>(&selection))
    {
        if (!m_engine.entities().is_valid(*entity))
            m_selection.clear();

        return;
    }

    if (const auto* mesh = std::get_if<omega::MeshHandle>(&selection))
    {
        if (!m_engine.graphics().assets().inspect(*mesh))
            m_selection.clear();
        return;
    }

    if (const auto* texture = std::get_if<omega::TextureHandle>(&selection))
    {
        if (!m_engine.graphics().assets().inspect(*texture))
            m_selection.clear();

        return;
    }

    if (const auto* material = std::get_if<MaterialSelection>(&selection))
    {
        const MaterialEditor* editor = m_material_editors.find(material->key);

        if (!editor || !editor->has(material->key, m_engine.graphics().assets()))
        {
            m_selection.clear();
        }
    }

    if (const auto* model = std::get_if<omega::ModelHandle>(&selection))
    {
        if (!m_models.is_valid(*model))
            m_selection.clear();

        return;
    }
}

void Editor::render(const RecentProjects& recent_projects, std::string_view scene_name, bool scene_dirty,
                    bool assets_dirty, bool input_blocked)
{
    m_hierarchy_content.set_scene_state(scene_name, scene_dirty);
    m_assets_panel.set_unsaved_status(assets_dirty);
    auto& window = m_engine.platform().window();

    if (input_blocked)
    {
        m_assets_panel.clear_file_drop_target();
        static_cast<void>(m_file_drops.take_events());
    }
    else
    {
        process_file_drops();
    }

    begin_preview_frame();

    validate_selection();

    m_camera_changed = validate_camera_selection();

    // Apply pending display mode transitions
    if (m_pending_display_mode)
    {
        m_camera_viewport.set_display_mode(*m_pending_display_mode);

        m_pending_display_mode.reset();
    }

    if (!input_blocked && !ImGui::GetIO().WantTextInput && ImGui::GetIO().KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_S, false))
    {
        m_scene_request = ImGui::GetIO().KeyShift ? SceneMenuAction::SaveSceneAs : SceneMenuAction::SaveAll;
    }

    // Display mode shortcuts
    if (!input_blocked && ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_display_mode(ImGui::GetIO().KeyShift ? ViewportDisplayMode::Immersive
                                                                      : ViewportDisplayMode::Expanded);
    }

    if (!input_blocked && m_camera_viewport.is_immersive() && ImGui::IsKeyPressed(ImGuiKey_Escape, false) &&
        !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
    {
        m_camera_viewport.set_display_mode(ViewportDisplayMode::Workspace);
    }

    // Entire application client area
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    PanelBounds work_area{viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y};

    // Main menu bar
    if (!m_camera_viewport.is_immersive())
    {
        const auto* selected_entity = std::get_if<omega::Entity>(&m_selection.get());

        const auto* active_project = m_engine.projects().active_project();
        const MainMenuBarData data{
            .editor_camera_selected = selected_entity && *selected_entity == m_camera_entity,
            .recent_projects = recent_projects.entries(),
            .active_project = active_project ? active_project->manifest_path() : std::filesystem::path{},
            .scene_name = scene_name,
        };
        auto result = m_main_menu_bar.render(window, data);

        if (result.project_request && !input_blocked)
            m_project_request = std::move(result.project_request);
        if (result.scene_request && !input_blocked)
            m_scene_request = result.scene_request;
        const float menu_height = std::clamp(result.height, 0.0f, work_area.height);

        work_area.y += menu_height;
        work_area.height -= menu_height;

        switch (result.action)
        {
        case MainMenuBarAction::InspectEditorCamera:
        {
            m_selection.set(m_camera_entity);

            m_properties_panel.select_content(m_inspector_content);

            // The inspector must be visible
            m_camera_viewport.set_display_mode(ViewportDisplayMode::Workspace);

            break;
        }

        case MainMenuBarAction::None:
            break;
        }
    }
    else
    {
        window.set_title_bar_regions({});
    }

    // Status bar
    PanelBounds status_bounds{};

    if (!m_camera_viewport.is_immersive())
    {
        const float status_height = std::clamp(m_status_bar.height(), 0.0f, work_area.height);
        status_bounds = {work_area.x, work_area.y + work_area.height - status_height, work_area.width, status_height};
        work_area.height -= status_height;
    }

    // Editor panels
    if (m_camera_viewport.is_workspace())
    {
        ImGui::BeginDisabled(input_blocked);
        render_panels(work_area);
        ImGui::EndDisabled();
    }

    // Available central viewport area
    ViewportRect available = camera_viewport_area(work_area);

    // Keep track of projection and camera changes
    // made through the viewport toolbar
    const CameraSelection previous_camera = m_camera_viewport.camera();
    const float previous_aspect = m_camera_viewport.aspect_ratio();

    // Viewport toolbar
    if (!m_camera_viewport.is_immersive() && available.size.y > m_viewport_toolbar.height())
    {
        const float toolbar_height = m_viewport_toolbar.height();

        std::optional<std::string> requested_pipeline;
        const ViewportToolbarAction action =
            m_viewport_toolbar.render(available, m_camera_viewport, m_transform_gizmo, m_highlight_settings,
                                      m_engine.graphics().scene_pipelines(), active_scene_pipeline(),
                                      requested_pipeline, m_pipeline ? &m_pipeline->debug_visualizations() : nullptr);

        if (requested_pipeline)
            request_scene_pipeline(*requested_pipeline);

        // Reserve the toolbar space
        available.position.y += toolbar_height;
        available.size.y -= toolbar_height;

        switch (action)
        {
        case ViewportToolbarAction::ToggleExpanded:
        {
            m_pending_display_mode =
                m_camera_viewport.is_expanded() ? ViewportDisplayMode::Workspace : ViewportDisplayMode::Expanded;

            break;
        }

        case ViewportToolbarAction::ToggleImmersive:
        {
            m_pending_display_mode = ViewportDisplayMode::Immersive;

            break;
        }

        case ViewportToolbarAction::CameraChanged:
        {
            m_camera_changed = true;

            break;
        }

        case ViewportToolbarAction::None:
            break;
        }
    }

    // Automatic aspect ratio is restricted to the
    // internal editor perspective camera
    const CameraSelection active_camera = m_camera_viewport.camera();
    const bool allow_auto_aspect = active_camera.entity == m_camera_entity;

    // Update the actual scene viewport
    const bool auto_projection_changed = m_camera_viewport.update(available, allow_auto_aspect);
    const bool manual_projection_changed =
        previous_camera == active_camera && std::abs(previous_aspect - m_camera_viewport.aspect_ratio()) > 0.0001f;

    // Invalidate cached projection data immediately
    if (auto_projection_changed || manual_projection_changed)
    {
        m_engine.cameras().invalidate(active_camera.entity, active_camera.type);

        // Also refresh camera-dependent rendering features
        m_camera_changed = true;
    }

    if (previous_camera != active_camera)
    {
        m_camera_changed = true;
    }

    // Modal project selection must not manipulate the scene behind it
    if (input_blocked)
    {
        m_editor_camera_controller.cancel_navigation();
        ImGuizmo::Enable(false);
    }
    else
    {
        update_editor_camera();

        if (!m_camera_viewport.is_immersive() && active_camera.entity == m_camera_entity)
            render_transform_gizmo();
    }

    // Collect world-space selection highlights
    update_selection_highlights();

    // Status bar
    if (!m_camera_viewport.is_immersive())
    {
        render_status_bar(status_bounds);
    }

    if (!input_blocked)
        render_import_errors();

    const bool popup_open = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);

    // File drops require the asset panels
    if (input_blocked || !m_camera_viewport.is_workspace() || popup_open)
    {
        m_assets_panel.clear_file_drop_target();
    }

    // Native window interactions must not interfere
    // with immersive mode or popup interactions
    if (input_blocked || m_camera_viewport.is_immersive() || popup_open)
    {
        window.set_title_bar_regions({});
    }
}

void Editor::render_previews()
{
    if (!m_preview_pipeline || !m_rendered_thumbnails || !m_texture_thumbnails)
        return;

    if (!m_asset_settings_content.generate_thumbnails())
        return;

    omega::ScopedCpuTimer timer(m_engine.performance(), "Editor Previews");
    auto& graphics = m_engine.graphics();
    const uint32_t frame_slot = graphics.current_frame();
    auto& frame = m_preview_frames.at(frame_slot);

    // Request CPU payloads before the shared asset scheduler runs
    m_texture_thumbnails->request_payloads();
    omega::AssetUsageContext usage{typeid(AssetConsumer)};
    if (!m_rendered_thumbnails->prepare_render(*m_preview_pipeline, usage))
        return;

    m_preview_renderer.execute(*frame.command_buffer, frame_slot, m_preview_frame_index);
    ogfx::SubmitDesc submit{};
    submit.command_buffers.push_back(frame.command_buffer.get());
    frame.in_flight = graphics.submissions().submit(graphics.device().queue(ogfx::QueueType::Graphics),
                                                    std::move(submit), std::move(usage));
    m_rendered_thumbnails->finish_render(*m_preview_pipeline, frame_slot);
    ++m_preview_frame_index;
}

void Editor::update_texture_thumbnails()
{
    if (!m_asset_settings_content.generate_thumbnails())
        return;

    if (m_texture_thumbnails)
        m_texture_thumbnails->update();
}

void Editor::set_pipeline(EditorPipeline& pipeline)
{
    m_pipeline = &pipeline;
    m_render_features_content.set_pipeline(pipeline);
}

std::string_view Editor::active_scene_pipeline() const
{
    return m_active_scene_pipeline;
}

void Editor::set_active_scene_pipeline(std::string id)
{
    m_active_scene_pipeline = std::move(id);
}

void Editor::request_scene_pipeline(std::string_view id)
{
    if (id == m_active_scene_pipeline)
        m_requested_scene_pipeline.reset();
    else
        m_requested_scene_pipeline = std::string(id);
}

std::optional<std::string> Editor::take_scene_pipeline_request()
{
    return std::exchange(m_requested_scene_pipeline, std::nullopt);
}

std::optional<ProjectMenuRequest> Editor::take_project_request()
{
    return std::exchange(m_project_request, std::nullopt);
}

std::optional<SceneMenuAction> Editor::take_scene_request()
{
    return std::exchange(m_scene_request, std::nullopt);
}

void Editor::reset_scene_selection()
{
    m_selection.clear();
    m_last_selection = {};
    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});
    m_editor_camera_controller.cancel_navigation();
}

void Editor::set_imgui_layer(ImGuiLayer& imgui)
{
    auto& graphics = m_engine.graphics();
    m_texture_thumbnails = std::make_unique<TextureThumbnailCache>(graphics, imgui);
    m_rendered_thumbnails = std::make_unique<RenderedThumbnailCache>(graphics, imgui);

    m_rendered_thumbnails->register_type(typeid(omega::MeshHandle),
                                         [this](PreviewPipeline& pipeline, const widgets::AssetBrowserKey& key)
                                         {
                                             if (!pipeline.set_mesh_preview({key.index, key.generation}))
                                                 return false;
                                             pipeline.set_material(m_mesh_preview_material);
                                             return true;
                                         });

    m_rendered_thumbnails->register_type(typeid(omega::MaterialHandle<omega::PbrOpaqueMaterial>),
                                         [](PreviewPipeline& pipeline, const widgets::AssetBrowserKey& key)
                                         {
                                             pipeline.set_material_preview({key.index, key.generation});
                                             return true;
                                         });

    m_rendered_thumbnails->register_type(
        typeid(omega::ModelHandle),

        // Preview configuration
        [this](PreviewPipeline& pipeline, const widgets::AssetBrowserKey& key)
        {
            const omega::ModelHandle handle{key.index, key.generation};

            const auto* model = m_models.get(handle);

            return model && pipeline.set_model_preview(*model);
        },

        // Model validity
        [this](const widgets::AssetBrowserKey& key) { return m_models.is_valid({key.index, key.generation}); },

        // Model content revision
        [this](const widgets::AssetBrowserKey& key) -> uint64_t
        {
            const auto* model = m_models.get({key.index, key.generation});
            if (!model)
                return 0;

            const auto& assets = m_engine.graphics().assets();

            uint64_t revision = 1;

            const auto combine = [&](omega::AssetId id)
            {
                const uint64_t value = assets.dependency_revision(id);
                revision ^=
                    value + omega::AssetIdHash{}(id) + 0x9e3779b97f4a7c15ull + (revision << 6) + (revision >> 2);
            };

            for (const auto& mesh : model->meshes)
            {
                for (const auto& primitive : mesh.primitives)
                {
                    combine(omega::AssetId::from(primitive.mesh));

                    combine(omega::AssetId::from(primitive.material));
                }
            }

            return revision;
        });

    m_texture_assets_content.set_thumbnail_cache(*m_texture_thumbnails);
    m_material_assets_content.set_texture_thumbnail_cache(*m_texture_thumbnails);
    m_material_assets_content.set_thumbnail_cache(*m_rendered_thumbnails);
    m_model_assets_content.set_thumbnail_cache(*m_rendered_thumbnails);
    m_mesh_assets_content.set_thumbnail_cache(*m_rendered_thumbnails);
    m_texture_inspector.set_thumbnail_cache(*m_texture_thumbnails);
    m_mesh_inspector.set_thumbnail_cache(*m_rendered_thumbnails);
    m_model_inspector.set_thumbnail_cache(*m_rendered_thumbnails);
}

omega::Entity Editor::editor_camera() const
{
    return m_camera_entity;
}

const CameraViewport& Editor::camera_viewport() const
{
    return m_camera_viewport;
}

bool Editor::camera_changed() const
{
    return m_camera_changed;
}

const SelectionHighlightSettings& Editor::highlight_settings() const
{
    return m_highlight_settings;
}

const HighlightDrawList& Editor::highlight_draw_list() const
{
    return m_highlight_draw_list;
}

void Editor::process_file_drops()
{
    auto batch = m_file_drops.take_events();

    if (batch.capture_failed)
    {
        m_import_errors.emplace_back("One or more dropped file paths "
                                     "could not be captured.");

        m_open_import_errors = true;
    }

    for (const auto& event : batch.events)
    {
        PanelContent* target = m_assets_panel.file_drop_target(event.x, event.y);

        if (!target)
            continue;

        for (const auto& path : event.paths)
        {
            try
            {
                if (target == &m_texture_assets_content)
                {
                    const auto handle = m_asset_importer.import_texture(path);

                    m_texture_assets_content.select(handle);
                }
                else if (target == &m_mesh_assets_content)
                {
                    const auto handles = m_asset_importer.import_meshes(path);

                    if (!handles.empty())
                    {
                        m_mesh_assets_content.select(handles.back());
                    }
                }
                else if (target == &m_model_assets_content)
                {
                    const auto handle = m_asset_importer.import_model(path);

                    m_model_assets_content.select(handle);
                }
                else
                {
                    throw std::runtime_error("This asset panel does not "
                                             "support file imports");
                }

                m_assets_panel.select_content(*target);
            }
            catch (const std::exception& exception)
            {
                const auto utf8 = path.filename().u8string();
                const std::string filename(utf8.begin(), utf8.end());
                m_import_errors.push_back(filename + ": " + exception.what());
                m_open_import_errors = true;
            }
        }
    }

    // The following editor render will publish
    // the drop region for the next frame
    m_assets_panel.clear_file_drop_target();
}

void Editor::render_import_errors()
{
    if (m_open_import_errors)
    {
        ImGui::OpenPopup("Asset Import");

        m_open_import_errors = false;
    }

    if (!ImGui::BeginPopupModal("Asset Import", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::TextUnformatted("Some files could not be imported.");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::BeginChild(
        "##ImportErrors",
        ImVec2(500.0f, std::min(240.0f, std::max(64.0f, static_cast<float>(m_import_errors.size()) * 64.0f))),
        ImGuiChildFlags_Borders);

    for (size_t i = 0; i < m_import_errors.size(); ++i)
    {
        if (i > 0)
            ImGui::Separator();

        ImGui::TextWrapped("%s", m_import_errors[i].c_str());
    }

    ImGui::EndChild();

    ImGui::Spacing();

    if (ImGui::Button("Close", ImVec2(100.0f, 0.0f)))
    {
        m_import_errors.clear();

        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void Editor::create_editor_camera()
{
    m_camera_entity = m_engine.entities().create_entity();
    omega::set_entity_name(m_camera_entity, m_engine.components(), "Editor Camera");

    omega::Transform transform;
    transform.position = {0.0f, 2.0f, 0.0f};
    transform.rotation = omega::Quaternion{0.70710678f, 0.0f, -0.70710678f, 0.0f};

    m_engine.components().add(m_camera_entity, transform);

    omega::PerspectiveCamera camera;
    camera.proj.aspect_ratio = m_camera_viewport.aspect_ratio();
    camera.proj.field_of_view = omega::radians(60.0f);
    camera.proj.near_plane = 0.1f;
    camera.proj.far_plane = 100.0f;

    m_engine.components().add(m_camera_entity, camera);

    omega::OrthogonalCamera orthographic;
    orthographic.proj.left = -8.0f;
    orthographic.proj.right = 8.0f;
    orthographic.proj.bottom = -4.5f;
    orthographic.proj.top = 4.5f;
    orthographic.proj.near_plane = 0.1f;
    orthographic.proj.far_plane = 100.0f;

    m_engine.components().add(m_camera_entity, orthographic);

    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});
}

bool Editor::validate_camera_selection()
{
    const CameraSelection selection = m_camera_viewport.camera();

    if (selection.entity == m_camera_entity && selection.type == omega::CameraType::Perspective)
        return false;

    auto& components = m_engine.components();

    bool valid = m_engine.entities().is_alive(selection.entity);

    if (valid)
    {
        switch (selection.type)
        {
        case omega::CameraType::Perspective:
            valid = components.has<omega::PerspectiveCamera>(selection.entity);
            break;

        case omega::CameraType::Orthographic:
            valid = components.has<omega::OrthogonalCamera>(selection.entity);
            break;

        default:
            valid = false;
            break;
        }
    }

    if (valid)
        return false;

    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});

    return true;
}

void Editor::update_selection_highlights()
{
    m_highlight_draw_list.clear();

    if (!m_highlight_settings.enabled)
        return;

    // Immersive mode should not display editor annotations
    if (m_camera_viewport.is_immersive())
        return;

    const auto& rect = m_camera_viewport.rect();
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
        return;

    // Only entity selections generate world-space highlights
    const auto* entity = std::get_if<omega::Entity>(&m_selection.get());
    if (!entity)
        return;

    // Don't visualize the internal editor camera
    if (*entity == m_camera_entity)
        return;

    if (!m_engine.entities().is_alive(*entity))
        return;

    const CameraSelection camera = m_camera_viewport.camera();
    const omega::Matrix4 entity_world = m_engine.transforms().get_world_matrix(*entity);
    const omega::CameraData camera_data = m_engine.cameras().get_camera_data(camera.entity, camera.type);

    // Use the inverse of the actual rendering view matrix
    const omega::Matrix4 camera_world = omega::inverse(camera_data.view);
    const omega::Vector3 entity_position = omega::Vector3(entity_world[3]);
    const omega::Vector4 clip = camera_data.view_projection * omega::Vector4(entity_position, 1.0f);

    omega::Vector3 pixel_right{0.0f};
    omega::Vector3 pixel_up{0.0f};

    const float viewport_width = rect.size.x;
    const float viewport_height = rect.size.y;

    const float projection_x = std::abs(camera_data.projection[0][0]);
    const float projection_y = std::abs(camera_data.projection[1][1]);

    constexpr float epsilon = 1e-6f;

#if OMEGA_CLIP_DEPTH_ZERO_TO_ONE
    const float near_clip_z = 0.0f;
#else
    const float near_clip_z = -clip.w;
#endif // OMEGA_CLIP_DEPTH_ZERO_TO_ONE

    if (std::isfinite(clip.w) && std::isfinite(clip.z) && clip.w > epsilon && clip.z >= near_clip_z &&
        clip.z <= clip.w && viewport_width > 0.0f && viewport_height > 0.0f && projection_x > epsilon &&
        projection_y > epsilon)
    {
        const float pixel_scale_x = 2.0f * clip.w / (viewport_width * projection_x);
        const float pixel_scale_y = 2.0f * clip.w / (viewport_height * projection_y);

        pixel_right = omega::Vector3(camera_world[0]) * pixel_scale_x;
        pixel_up = omega::Vector3(camera_world[1]) * pixel_scale_y;
    }

    const ImVec4 color = visualization_colors::orange;

    ComponentHighlightContext context{.entity = *entity,
                                      .world_matrix = entity_world,
                                      .view_camera = camera.entity,
                                      .view_camera_type = camera.type,
                                      .view_position = omega::Vector3(camera_world[3]),
                                      .view_forward = omega::Vector3(-camera_world[2]),
                                      .view_pixel_right = pixel_right,
                                      .view_pixel_up = pixel_up,
                                      .draw = m_highlight_draw_list,
                                      .color = {color.x, color.y, color.z, color.w}};

    m_component_highlights.draw(*entity, m_engine.components(), context, m_highlight_settings);
}

void Editor::render_status_bar(const PanelBounds& bounds)
{
    auto& entities = m_engine.entities();

    StatusBarData data;

    // Scene entity count
    data.entity_count = entities.entity_count();

    // Exclude the internal editor camera
    if (entities.is_alive(m_camera_entity) && data.entity_count > 0)
    {
        --data.entity_count;
    }

    // Selected object
    const Selection& selection = m_selection.get();

    if (const auto* entity = std::get_if<omega::Entity>(&selection))
    {
        if (entities.is_alive(*entity))
        {
            data.selected_object = omega::entity_display_name(*entity, m_engine.components());
        }
    }
    else if (const auto* mesh = std::get_if<omega::MeshHandle>(&selection))
    {
        data.selected_object = "Mesh " + std::to_string(mesh->index);
    }
    else if (const auto* texture = std::get_if<omega::TextureHandle>(&selection))
    {
        data.selected_object = "Texture " + std::to_string(texture->index);
    }
    else if (const auto* material = std::get_if<MaterialSelection>(&selection))
    {
        data.selected_object = "Material " + std::to_string(material->key.index);
    }
    else if (const auto* model = std::get_if<omega::ModelHandle>(&selection))
    {
        data.selected_object = "Model " + std::to_string(model->index);
    }

    // Camera viewport dimensions
    data.viewport_size = m_camera_viewport.rect().size;

    // Frame rate
    data.fps = ImGui::GetIO().Framerate;

    m_status_bar.render(bounds, data);
}

void Editor::update_editor_camera()
{
    omega::Entity selected_entity;

    if (const auto* entity = std::get_if<omega::Entity>(&m_selection.get()))
    {
        if (*entity != m_camera_entity && m_engine.entities().is_alive(*entity))
        {
            selected_entity = *entity;
        }
    }

    m_editor_camera_controller.update(ImGui::GetIO().DeltaTime, m_camera_viewport, m_editor_camera_controls, m_engine,
                                      m_camera_entity, selected_entity);
}

void Editor::render_panels(const PanelBounds& work_area)
{
    // Assets
    m_assets_panel.render(work_area);

    const PanelBounds& bottom = m_bottom_slot.bounds();

    // Reserve the bottom panel's space
    PanelBounds remaining = work_area;

    remaining.height = std::clamp(bottom.y - work_area.y, 0.0f, work_area.height);

    // Hierarchy
    m_hierarchy_panel.render(remaining);

    // Validate any selection changes
    validate_selection();

    const Selection selection = m_selection.get();

    // Activate the inspector when selecting a different object
    if (selection != m_last_selection)
    {
        if (!std::holds_alternative<std::monostate>(selection))
        {
            m_properties_panel.select_content(m_inspector_content);
        }
    }

    // Properties
    m_properties_panel.render(remaining);

    // Inspectors themselves can also change the selection
    m_last_selection = m_selection.get();
}

ViewportRect Editor::camera_viewport_area(const PanelBounds& work_area) const
{
    ViewportRect available{{work_area.x, work_area.y}, {work_area.width, work_area.height}};

    if (m_camera_viewport.is_workspace())
    {
        const PanelBounds& left = m_left_slot.bounds();
        const PanelBounds& right = m_right_slot.bounds();
        const PanelBounds& bottom = m_bottom_slot.bounds();

        const float x_min = left.x + left.width;
        const float x_max = right.x;
        const float y_min = work_area.y;
        const float y_max = bottom.y;

        available.position = {x_min, y_min};

        available.size = {std::max(0.0f, x_max - x_min), std::max(0.0f, y_max - y_min)};
    }

    return available;
}

void Editor::render_transform_gizmo()
{
    const CameraSelection selection = m_camera_viewport.camera();

    const omega::CameraData& camera_data = m_engine.cameras().get_camera_data(selection.entity, selection.type);

    omega::Entity selected_entity;

    if (const auto* entity = std::get_if<omega::Entity>(&m_selection.get()))
    {
        if (*entity != m_camera_entity && m_engine.entities().is_alive(*entity))
        {
            selected_entity = *entity;
        }
    }

    m_transform_gizmo.render(m_camera_viewport, selected_entity, camera_data.view, camera_data.projection,
                             m_engine.components(), m_engine.transforms(), m_engine.hierarchy(),
                             m_editor_camera_controller.is_navigating());
}

} // namespace omega_editor
