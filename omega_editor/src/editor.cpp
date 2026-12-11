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

#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/material_thumbnail_cache.hpp>

#include <ogfx/command_pool.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/fence.hpp>

#include <imgui.h>

#include <algorithm>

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

Editor::Editor(omega::Engine& engine)
    : m_engine(engine), m_preview_renderer(engine.graphics().physical_device(), engine.graphics().device(),
                                           engine.graphics().resource_allocator()),
      m_camera_viewport(engine.components()), m_viewport_toolbar(engine.components(), m_camera_entity)
{
}

Editor::~Editor()
{
    m_engine.graphics().wait();

    if (m_material_thumbnails && m_preview_pipeline)
        m_material_thumbnails->clear(*m_preview_pipeline);

    m_material_thumbnails.reset();
    m_texture_thumbnails.reset();
}

void Editor::initialize()
{
    create_editor_camera();

    register_component_editors(m_component_editors);
    register_render_feature_editors(m_render_feature_editors, m_engine.components());
    register_material_editors(m_material_editors);

    m_hierarchy_panel.set_content(m_hierarchy_content);
    m_properties_panel.add_content(m_inspection_content);
    m_properties_panel.add_content(m_texture_inspection_content);
    m_properties_panel.add_content(m_material_inspection_content);
    m_properties_panel.add_content(m_editor_camera_content);
    m_properties_panel.add_content(m_performance_content);
    m_properties_panel.add_content(m_render_features_content);
    m_assets_panel.add_content(m_texture_assets_content);
    m_assets_panel.add_content(m_material_assets_content);

    const auto texture_thumbnail = [this](omega::TextureHandle handle)
    {
        return m_texture_assets_content.get_thumbnail(handle);
    };
    
    const auto select_texture = [this](omega::TextureHandle handle)
    {
        if (!m_texture_assets_content.select(handle))
            return;
    
        m_assets_panel.select_content(m_texture_assets_content);
        m_properties_panel.select_content(m_texture_inspection_content);
    };
    
    const auto select_material = [this](const widgets::AssetBrowserKey& key)
    {
        if (!m_material_assets_content.select(key))
            return;
    
        m_assets_panel.select_content(m_material_assets_content);
        m_properties_panel.select_content(m_material_inspection_content);
    };
    
    // Material inspector
    m_material_inspection_content.set_texture_callbacks(texture_thumbnail, select_texture);
    
    // Component inspector
    m_inspection_content.set_context(
    {
        .materials =
        {
            .materials = m_engine.graphics().materials(),
            .editors = m_material_editors,
            .select_material = select_material,
    
            .textures = m_engine.graphics().textures(),
            .texture_thumbnail = texture_thumbnail,
            .select_texture = select_texture,
            .material_thumbnail = [this](const widgets::AssetBrowserKey& key)
            {
                return m_material_assets_content.get_thumbnail(key, true);
            }
        }
    });

    initialize_preview_renderer();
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
        frame.upload_command_buffer = std::make_unique<ogfx::CommandBuffer>(*frame.command_pool);
        frame.in_flight = std::make_unique<ogfx::Fence>(device, true);
    }

    // Preview pipeline
    m_preview_pipeline = &m_preview_renderer.create_pipeline<PreviewPipeline>();
    m_preview_renderer.set_active_pipeline(0);

    PreviewPipelineDesc desc{m_engine.graphics(), m_preview_material_usage};
    m_preview_renderer.setup<PreviewPipeline>(desc);
    m_preview_renderer.compile();
}

void Editor::begin_preview_frame()
{
    const uint32_t frame_index = m_engine.graphics().current_frame();
    PreviewFrame& frame = m_preview_frames.at(frame_index);

    frame.in_flight->wait();

    if (m_texture_thumbnails)
        m_texture_thumbnails->begin_frame(frame_index);

    if (m_material_thumbnails)
        m_material_thumbnails->begin_frame(frame_index);
}

void Editor::render()
{
    begin_preview_frame();

    m_camera_changed = validate_camera_selection();

    // Fullscreen shortcut
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
    }

    // Main menu bar
    if (ImGui::BeginMainMenuBar())
    {
        const float icon_size = ImGui::GetFrameHeight();
        ImGui::Dummy(ImVec2(icon_size, icon_size));

        icons::draw_omega(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size);

        ImGui::SameLine();

        // Menu items
        {
            const Fonts::ScopedFont font(Fonts::semibold());
            ImGui::Text("Omega Engine");
        }

        ImGui::EndMainMenuBar();
    }

    // Editor workspace
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    PanelBounds work_area{viewport->WorkPos.x, viewport->WorkPos.y, viewport->WorkSize.x, viewport->WorkSize.y};

    // Reserve the status bar's space
    const float status_height = std::clamp(m_status_bar.height(), 0.0f, std::max(0.0f, work_area.height));

    const PanelBounds status_bounds{work_area.x, work_area.y + work_area.height - status_height, work_area.width, status_height};

    work_area.height -= status_height;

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
    render_status_bar(status_bounds);
}

void Editor::render_previews()
{
    if (!m_preview_pipeline || !m_texture_thumbnails || !m_material_thumbnails)
        return;

    omega::ScopedCpuTimer timer(m_engine.performance(), "Editor Previews");

    auto& graphics = m_engine.graphics();

    const uint32_t frame_slot = graphics.current_frame();

    PreviewFrame& frame = m_preview_frames.at(frame_slot);

    // Texture thumbnails
    {
        omega::ScopedCpuTimer timer(m_engine.performance(), "Texture Thumbnails");

        frame.upload_command_buffer->reset();
        frame.upload_command_buffer->begin();

        m_texture_thumbnails->record_uploads(*frame.upload_command_buffer, frame_slot);

        frame.upload_command_buffer->end();
    }

    // Material thumbnails
    {
        omega::ScopedCpuTimer timer(m_engine.performance(), "Material Thumbnails");

        m_material_thumbnails->prepare_render(*m_preview_pipeline);

        m_preview_material_usage.update(graphics.materials());

        m_preview_renderer.execute(*frame.command_buffer, frame_slot, m_preview_frame_index);
    }

    // Submit previews
    {
        omega::ScopedCpuTimer timer(m_engine.performance(), "Preview Submission");

        ogfx::SubmitDesc submit_desc{};

        submit_desc.command_buffers.push_back(frame.upload_command_buffer.get());
        submit_desc.command_buffers.push_back(frame.command_buffer.get());

        submit_desc.fence = frame.in_flight.get();

        frame.in_flight->reset();

        graphics.device().queue(ogfx::QueueType::Graphics).submit(submit_desc);
    }

    m_material_thumbnails->finish_render(*m_preview_pipeline, frame_slot);

    ++m_preview_frame_index;
}

void Editor::set_pipeline(orenderer::RenderPipeline& pipeline)
{
    m_render_features_content.set_pipeline(pipeline);
}

void Editor::set_imgui_layer(ImGuiLayer& imgui)
{
    auto& graphics = m_engine.graphics();

    // Texture thumbnails
    m_texture_thumbnails = std::make_unique<TextureThumbnailCache>(graphics, imgui);

    // Material thumbnails
    m_material_thumbnails = std::make_unique<MaterialThumbnailCache>(graphics, imgui);

    m_material_thumbnails->register_material<omega::PbrOpaqueMaterial>(
        [](PreviewPipeline& pipeline, omega::MaterialHandle<omega::PbrOpaqueMaterial> material)
        {
            pipeline.set_material(material);
        });

    // Connect panels
    m_texture_assets_content.set_thumbnail_cache(*m_texture_thumbnails);

    m_material_assets_content.set_texture_thumbnail_cache(*m_texture_thumbnails);
    m_material_assets_content.set_thumbnail_cache(*m_material_thumbnails);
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

void Editor::create_editor_camera() 
{
    m_camera_entity = m_engine.entities().create_entity();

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

    // Selected entity
    if (entities.is_alive(m_selected_entity))
    {
        data.selected_entity = omega::entity_display_name(m_selected_entity, m_engine.components());
    }

    // Camera viewport dimensions
    data.viewport_size = m_camera_viewport.rect().size;

    // Frame rate
    data.fps = ImGui::GetIO().Framerate;

    m_status_bar.render(bounds, data);
}

void Editor::update_editor_camera()
{
    m_editor_camera_controller.update(ImGui::GetIO().DeltaTime, m_camera_viewport, m_editor_camera_controls, m_engine, m_camera_entity, m_selected_entity);
}

void Editor::render_panels(const PanelBounds& work_area)
{
    // The bottom panel occupies the full workspace width
    m_assets_panel.render(work_area);

    const PanelBounds& bottom = m_bottom_slot.bounds();

    // Reserve the bottom panel's space
    PanelBounds remaining = work_area;

    remaining.height = std::clamp(bottom.y - work_area.y, 0.0f, work_area.height);

    // Side panels occupy the remaining height.
    m_hierarchy_panel.render(remaining);
    m_properties_panel.render(remaining);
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
    m_transform_gizmo.render(m_camera_viewport, m_selected_entity, camera_data.view, camera_data.projection,
                             m_engine.components(), m_engine.transforms(), m_engine.hierarchy(),
                             m_editor_camera_controller.is_navigating());
}

} // namespace omega_editor