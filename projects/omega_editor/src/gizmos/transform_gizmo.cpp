#include <omega_editor/gizmos/transform_gizmo.hpp>
#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/quaternion.hpp>

#include <imgui.h>

namespace omega_editor
{

void TransformGizmo::handle_shortcuts()
{
    ImGuiIO& io = ImGui::GetIO();

    if (io.WantTextInput || ImGuizmo::IsUsing())
        return;

    if (ImGui::IsKeyPressed(ImGuiKey_Q, false))
        toggle_enabled();
    else if (ImGui::IsKeyPressed(ImGuiKey_W, false))
        set_operation(ImGuizmo::TRANSLATE);
    else if (ImGui::IsKeyPressed(ImGuiKey_E, false))
        set_operation(ImGuizmo::ROTATE);
    else if (ImGui::IsKeyPressed(ImGuiKey_R, false))
        set_operation(ImGuizmo::SCALE);
}

void TransformGizmo::render(const CameraViewport& viewport, omega::Entity selected_entity, const glm::mat4& view_matrix,
                            const glm::mat4& projection_matrix, omega::ComponentSystem& components,
                            omega::TransformSystem& transforms, omega::HierarchySystem& hierarchy,
                            bool navigation_active, SceneDocument& document)
{
    const ImGuiIO& io = ImGui::GetIO();
    const bool allow_gizmo = !navigation_active && !io.KeyAlt;
    if (allow_gizmo && !ImGui::IsMouseDown(ImGuiMouseButton_Right) && !ImGui::IsMouseDown(ImGuiMouseButton_Middle))
    {
        handle_shortcuts();
    }

    ImGuizmo::Enable(m_enabled && allow_gizmo);

    if (!m_enabled)
        return;

    if (selected_entity == omega::Entity{})
        return;

    if (!components.has<omega::Transform>(selected_entity))
        return;

    const ViewportRect& rect = viewport.rect();

    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
        return;

    ImGuizmo::SetOrthographic(viewport.camera().type == omega::CameraType::Orthographic);
    ImGuizmo::SetDrawlist(ImGui::GetForegroundDrawList());

    ImGuizmo::SetRect(rect.position.x, rect.position.y, rect.size.x, rect.size.y);

    // The gizmo manipulates world-space transforms
    omega::Matrix4 world_matrix = transforms.get_world_matrix(selected_entity);

    // Scaling is always local in ImGuizmo
    const ImGuizmo::MODE mode = m_operation == ImGuizmo::SCALE ? ImGuizmo::LOCAL : m_mode;

    omega::Matrix4 gizmo_projection = projection_matrix;

#if OMEGA_PROJECTION_FLIP_Y
    gizmo_projection[1][1] *= -1.0f;
#endif // OMEGA_PROJECTION_FLIP_Y

    float snap[3] = {};

    const float* snap_ptr = nullptr;
    if (m_snapping_enabled)
    {
        switch (m_operation)
        {
        case ImGuizmo::TRANSLATE:
            snap[0] = m_translation_snap;
            snap[1] = m_translation_snap;
            snap[2] = m_translation_snap;
            break;

        case ImGuizmo::ROTATE:
            snap[0] = m_rotation_snap;
            break;

        case ImGuizmo::SCALE:
            snap[0] = m_scale_snap;
            break;

        default:
            break;
        }

        snap_ptr = snap;
    }

    const bool changed = ImGuizmo::Manipulate(reinterpret_cast<const float*>(&view_matrix),
                                              reinterpret_cast<const float*>(&gizmo_projection), m_operation, mode,
                                              reinterpret_cast<float*>(&world_matrix), nullptr, snap_ptr);

    const auto* transform = components.get<omega::Transform>(selected_entity);
    const bool active = ImGuizmo::IsUsing();
    const auto source = SceneDocument::TransformSource::Gizmo;
    if (!changed)
    {
        document.preview_transform(selected_entity, *transform, source, active);
        return;
    }

    // Convert the manipulated world matrix back to local space
    omega::Matrix4 local_matrix = world_matrix;
    const omega::Entity parent = hierarchy.get_parent(selected_entity);
    if (parent != omega::Entity{})
    {
        const omega::Matrix4 parent_world = transforms.get_world_matrix(parent);
        local_matrix = omega::inverse(parent_world) * world_matrix;
    }

    // Decompose the resulting local transformation
    omega::Vector3 scale;
    omega::Quaternion rotation;
    omega::Vector3 position;
    omega::Vector3 skew;
    omega::Vector4 perspective;
    if (!omega::decompose(local_matrix, scale, rotation, position, skew, perspective))
    {
        document.preview_transform(selected_entity, *transform, source, active);
        return;
    }

    document.preview_transform(selected_entity,
                               {.position = position, .rotation = omega::normalize(rotation), .scale = scale}, source,
                               active);
}

ImGuizmo::OPERATION TransformGizmo::operation() const
{
    return m_operation;
}

void TransformGizmo::set_operation(ImGuizmo::OPERATION operation)
{
    m_operation = operation;
    m_enabled = true;
}

bool TransformGizmo::snapping_enabled() const
{
    return m_snapping_enabled;
}

void TransformGizmo::set_snapping_enabled(bool enabled)
{
    m_snapping_enabled = enabled;
}

float TransformGizmo::translation_snap() const
{
    return m_translation_snap;
}

float TransformGizmo::rotation_snap() const
{
    return m_rotation_snap;
}

float TransformGizmo::scale_snap() const
{
    return m_scale_snap;
}

void TransformGizmo::set_translation_snap(float value)
{
    m_translation_snap = std::max(value, 0.001f);
}

void TransformGizmo::set_rotation_snap(float value)
{
    m_rotation_snap = std::clamp(value, 0.1f, 180.0f);
}

void TransformGizmo::set_scale_snap(float value)
{
    m_scale_snap = std::max(value, 0.001f);
}

bool TransformGizmo::enabled() const
{
    return m_enabled;
}

void TransformGizmo::set_enabled(bool enabled)
{
    m_enabled = enabled;
}

void TransformGizmo::toggle_enabled()
{
    set_enabled(!m_enabled);
}

void TransformGizmo::toggle_operation(ImGuizmo::OPERATION operation)
{
    if (m_enabled && m_operation == operation)
    {
        set_enabled(false);
        return;
    }

    set_operation(operation);
}

void TransformGizmo::reset_snap_settings()
{
    m_translation_snap = default_translation_snap;
    m_rotation_snap = default_rotation_snap;
    m_scale_snap = default_scale_snap;
}

} // namespace omega_editor
