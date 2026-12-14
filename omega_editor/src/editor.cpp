#include <omega_editor/editor.hpp>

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
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

#include <omega_editor/rendering/asset_consumer.hpp>

#include <ogfx/command_pool.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/fence.hpp>

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace
{

void draw_viewport_outline(const omega_editor::ViewportRect& rect)
{
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
        return;

    const ImVec2 min = rect.position;
    const ImVec2 max(rect.position.x + rect.size.x, rect.position.y + rect.size.y);
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();

    draw_list->AddRect(min, max, IM_COL32(140, 150, 170, 150), 0.0f, 0, 1.0f);
}

} // namespace

namespace omega_editor
{

Editor::Editor(omega::Engine& engine, omega::ModelSystem& models)
    : m_engine(engine), m_models(models), m_preview_renderer(engine.graphics().physical_device(), engine.graphics().device(),
                                           engine.graphics().resource_allocator()),
      m_camera_viewport(engine.components()), m_viewport_toolbar(engine.components(), m_camera_entity)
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

    // Thumbnail providers
    const auto mesh_thumbnail =
        [this](omega::MeshHandle handle)
        {
            return m_mesh_assets_content.get_thumbnail(
                handle,
                true);
        };

    const auto texture_thumbnail =
        [this](omega::TextureHandle handle)
        {
            return m_texture_assets_content.get_thumbnail(handle);
        };

    const auto material_thumbnail =
        [this](const widgets::AssetBrowserKey& key)
        {
            return m_material_assets_content.get_thumbnail(key, true);
        };

    // Navigation
    const auto select_mesh =
        [this](omega::MeshHandle handle)
        {
            if (!m_mesh_assets_content.select(handle))
                return;

            m_assets_panel.select_content(m_mesh_assets_content);
            m_properties_panel.select_content(m_inspector_content);
        };

    const auto select_texture =
        [this](omega::TextureHandle handle)
        {
            if (!m_texture_assets_content.select(handle))
                return;

            m_assets_panel.select_content(m_texture_assets_content);
            m_properties_panel.select_content(m_inspector_content);
        };

    const auto select_material =
        [this](const widgets::AssetBrowserKey& key)
        {
            if (!m_material_assets_content.select(key))
                return;

            m_assets_panel.select_content(
                m_material_assets_content);

            m_properties_panel.select_content(
                m_inspector_content);
        };

    // Shared material editor context
    MaterialEditorContext material_context
    {
        .assets = m_engine.graphics().assets(),
        .editors = m_material_editors,
        .select_material = select_material,
        .texture_thumbnail = texture_thumbnail,
        .select_texture = select_texture,
        .material_thumbnail = material_thumbnail
    };

    // Material inspector
    m_material_inspector.set_context(material_context);

    // Entity inspector
    m_entity_inspector.set_context(
    {
        .materials = std::move(material_context),
    
        .meshes =
        {
            .assets = m_engine.graphics().assets(),
            .mesh_thumbnail = mesh_thumbnail,
            .select_mesh = select_mesh
        }
    });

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

        frame.command_pool = std::make_unique<ogfx::CommandPool>(device, device.queue(ogfx::QueueType::Graphics), pool_desc);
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

    if (m_texture_thumbnails) m_texture_thumbnails->begin_frame(frame_index);
    if (m_rendered_thumbnails) m_rendered_thumbnails->begin_frame(frame_index);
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
        if (!m_engine.graphics().assets().inspect(*mesh)) m_selection.clear();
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

void Editor::render()
{
    auto& window = m_engine.platform().window();
    window.set_title_bar_drag_region({});

    process_file_drops();

    begin_preview_frame();

    validate_selection();

    m_camera_changed = validate_camera_selection();

    // Fullscreen shortcut
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
    }

    // Main menu bar
    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 8.0f));

    if (!m_camera_viewport.fullscreen() && ImGui::BeginMainMenuBar())
    {
        const float icon_size = ImGui::GetFrameHeight();

        ImGui::Dummy(ImVec2(icon_size, icon_size));

        icons::draw_omega(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size);

        ImGui::SameLine();

        {
            const Fonts::ScopedFont font(Fonts::semibold());

            ImGui::TextUnformatted("Omega Engine");
        }

        ImGui::SameLine();

        ImGui::Separator();

        const auto* selected_entity = std::get_if<omega::Entity>(&m_selection.get());

        const bool camera_selected = selected_entity && *selected_entity == m_camera_entity;

        // Editor camera shortcut
        {
            const Fonts::ScopedFont font(Fonts::medium());

            const ImGuiStyle& style = ImGui::GetStyle();

            const float height = ImGui::GetFrameHeight();
            const float camera_icon_size = ImGui::GetTextLineHeight();

            const char* label = "Editor Camera";

            const float width = style.FramePadding.x * 2.0f + camera_icon_size + style.ItemInnerSpacing.x +
                                ImGui::CalcTextSize(label).x;

            ImGui::PushStyleColor(ImGuiCol_Button, camera_selected ? ImGui::GetStyleColorVec4(ImGuiCol_Header)
                                                                   : ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

            const bool clicked = ImGui::Button("##InspectEditorCamera", ImVec2(width, height));

            ImGui::PopStyleColor();

            if (ImGui::IsItemVisible())
            {
                const ImVec2 min = ImGui::GetItemRectMin();
                const ImVec2 max = ImGui::GetItemRectMax();

                const float center_y = (min.y + max.y) * 0.5f;

                ImDrawList* draw = ImGui::GetWindowDrawList();

                const float x = min.x + style.FramePadding.x;

                const ImU32 color = ImGui::GetColorU32(
                    camera_selected || ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);

                icons::draw_camera(draw, ImVec2(x, center_y - camera_icon_size * 0.5f), camera_icon_size,
                                               color);

                draw->AddText(ImVec2(x + camera_icon_size + style.ItemInnerSpacing.x,
                                     center_y - ImGui::GetTextLineHeight() * 0.5f),
                              color, label);
            }

            ImGui::SetItemTooltip("Inspect editor camera");

            if (clicked)
            {
                m_selection.set(m_camera_entity);

                m_properties_panel.select_content(m_inspector_content);

                // Restore the editor panels if necessary.
                if (m_camera_viewport.fullscreen())
                {
                    m_camera_viewport.toggle_fullscreen();
                    m_viewport_toolbar.show();
                }
            }
        }

        m_title_bar.render_window_controls(window);

        ImGui::EndMainMenuBar();
    }

    ImGui::PopStyleVar();

    // Editor workspace
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    PanelBounds work_area{viewport->WorkPos.x, viewport->WorkPos.y, viewport->WorkSize.x, viewport->WorkSize.y};
    const float status_height = std::clamp(m_status_bar.height(), 0.0f, std::max(0.0f, work_area.height));
    const PanelBounds status_bounds{work_area.x, work_area.y + work_area.height - status_height, work_area.width, status_height};

    if (!m_camera_viewport.fullscreen())
    {
        // Reserve the status bar's space
        work_area.height -= status_height;
    }

    // Editor panels
    if (!m_camera_viewport.fullscreen())
        render_panels(work_area);

    // Viewport toolbar
    const ViewportToolbarAction action = m_viewport_toolbar.render(m_camera_viewport, m_transform_gizmo);
    switch (action)
    {
    case ViewportToolbarAction::ToggleFullscreen:
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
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

    update_camera_viewport(work_area);

    if (!m_camera_viewport.fullscreen())
        draw_viewport_outline(m_camera_viewport.rect());

    update_editor_camera();

    if (m_camera_viewport.camera().entity == m_camera_entity)
        render_transform_gizmo();

    // Editor status bar
    if (!m_camera_viewport.fullscreen())
        render_status_bar(status_bounds);

    render_import_errors();

    if (m_camera_viewport.fullscreen() || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
    {
        m_assets_panel.clear_file_drop_target();
        window.set_title_bar_drag_region({});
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

    // Request CPU payloads before the shared asset scheduler runs.
    m_texture_thumbnails->request_payloads();
    omega::AssetUsageContext usage{typeid(AssetConsumer)};
    if (!m_rendered_thumbnails->prepare_render(*m_preview_pipeline, usage)) return;

    m_preview_renderer.execute(*frame.command_buffer, frame_slot, m_preview_frame_index);
    ogfx::SubmitDesc submit{};
    submit.command_buffers.push_back(frame.command_buffer.get());
    frame.in_flight = graphics.submissions().submit(
        graphics.device().queue(ogfx::QueueType::Graphics), std::move(submit), std::move(usage));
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

void Editor::set_pipeline(orenderer::RenderPipeline& pipeline)
{
    m_render_features_content.set_pipeline(pipeline);
}

void Editor::set_imgui_layer(ImGuiLayer& imgui)
{
    auto& graphics = m_engine.graphics();
    m_texture_thumbnails = std::make_unique<TextureThumbnailCache>(graphics, imgui);
    m_rendered_thumbnails = std::make_unique<RenderedThumbnailCache>(graphics, imgui);

    m_rendered_thumbnails->register_type(typeid(omega::MeshHandle),
        [this](PreviewPipeline& pipeline, const widgets::AssetBrowserKey& key)
        {
            if (!pipeline.set_mesh_preview({key.index, key.generation})) return false;
            pipeline.set_material(m_mesh_preview_material);
            return true;
        });

    m_rendered_thumbnails->register_type(typeid(omega::MaterialHandle<omega::PbrOpaqueMaterial>),
        [](PreviewPipeline& pipeline, const widgets::AssetBrowserKey& key)
        {
            pipeline.set_material_preview({key.index, key.generation});
            return true;
        });

    m_rendered_thumbnails->register_type(typeid(omega::ModelHandle),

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
                revision ^= value + omega::AssetIdHash{}(id) + 0x9e3779b97f4a7c15ull + (revision << 6) + (revision >> 2);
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
                    throw std::runtime_error("This asset panel does not " "support file imports");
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

    // Inspectors themselves can also change the selection.
    m_last_selection = m_selection.get();
}

void Editor::update_camera_viewport(const PanelBounds& work_area)
{
    const ImVec2 origin(work_area.x, work_area.y);

    const ImVec2 size(work_area.width, work_area.height);

    ViewportRect available{origin, size};

    if (!m_camera_viewport.fullscreen())
    {
        constexpr float padding = 8.0f;

        const PanelBounds& left = m_left_slot.bounds();
        const PanelBounds& right = m_right_slot.bounds();
        const PanelBounds& bottom = m_bottom_slot.bounds();

        const float x_min = left.x + left.width + padding;
        const float x_max = right.x - padding;

        const float y_min = origin.y;
        const float y_max = bottom.y - padding;

        available.position.x = x_min;
        available.position.y = y_min;

        available.size.x = std::max(0.0f, x_max - x_min);
        available.size.y = std::max(0.0f, y_max - y_min);
    }

    m_camera_viewport.update(available);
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