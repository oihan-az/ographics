#include <omega_editor/editor.hpp>

#include <omega_editor/component_editor/register_component_editors.hpp>
#include <omega_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_editor/material_editor/register_material_editors.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>
#include <omega/core/component/component_system.hpp>

#include <omega/engine/engine.hpp>
#include <omega/transform/transform.hpp>
#include <omega/camera/camera.hpp>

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
    : m_engine(engine), m_camera_viewport(engine.components()), m_viewport_toolbar(engine.components(), m_camera_entity)
{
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

    m_material_inspection_content.set_texture_callbacks(
        [this](omega::TextureHandle handle) 
        { 
            return m_texture_assets_content.get_thumbnail(handle); 
        },

        [this](omega::TextureHandle handle)
        {
            if (!m_texture_assets_content.select(handle))
                return;

            m_assets_panel.select_content(m_texture_assets_content);

            m_properties_panel.select_content(m_texture_inspection_content);
        }
    );
}

void Editor::render()
{
    m_camera_changed = validate_camera_selection();

    // Fullscreen shortcut
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
    }

    // Editor panels
    if (!m_camera_viewport.fullscreen())
        render_panels();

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

    update_camera_viewport();

    if (!m_camera_viewport.fullscreen())
        draw_viewport_outline(m_camera_viewport.rect());

    update_editor_camera();

    if (m_camera_viewport.camera().entity == m_camera_entity)
        render_transform_gizmo();
}

void Editor::set_pipeline(orenderer::RenderPipeline& pipeline)
{
    m_render_features_content.set_pipeline(pipeline);
}

void Editor::set_imgui_layer(ImGuiLayer& imgui)
{
    m_texture_assets_content.set_thumbnail_cache(imgui.thumbnails());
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

void Editor::update_editor_camera()
{
    m_editor_camera_controller.update(ImGui::GetIO().DeltaTime, m_camera_viewport, m_editor_camera_controls, m_engine, m_camera_entity, m_selected_entity);
}

void Editor::render_panels()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    const PanelBounds work_area{viewport->WorkPos.x, viewport->WorkPos.y, viewport->WorkSize.x, viewport->WorkSize.y};

    // The bottom panel occupies the full width
    m_assets_panel.render(work_area);
    const PanelBounds& bottom = m_bottom_slot.bounds();

    // Reserve the bottom panel's space
    PanelBounds remaining = work_area;
    remaining.height = std::clamp(bottom.y - work_area.y, 0.0f, work_area.height);

    // Side panels occupy the remaining height
    m_hierarchy_panel.render(remaining);
    m_properties_panel.render(remaining);
}

void Editor::update_camera_viewport()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    const ImVec2 origin = viewport->WorkPos;
    const ImVec2 size = viewport->WorkSize;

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