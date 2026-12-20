#ifndef OMEGA_EDITOR_TRANSFORM_GIZMO_HPP
#define OMEGA_EDITOR_TRANSFORM_GIZMO_HPP

#include <omega_editor/layout/camera_viewport.hpp>

#include <omega_ecs/entity/entity.hpp>

#include <ImGuizmo.h>
#include <glm/mat4x4.hpp>

namespace omega
{

class ComponentSystem;
class TransformSystem;
class HierarchySystem;

} // namespace omega

namespace omega_editor
{

class SceneDocument;

class TransformGizmo
{
  public:
    void render(const CameraViewport& viewport, omega::Entity selected_entity, const glm::mat4& view_matrix,
                const glm::mat4& projection_matrix, omega::ComponentSystem& components,
                omega::TransformSystem& transforms, omega::HierarchySystem& hierarchy, bool navigation_active,
                SceneDocument& document);

    ImGuizmo::OPERATION operation() const;
    void set_operation(ImGuizmo::OPERATION operation);

    bool snapping_enabled() const;
    void set_snapping_enabled(bool enabled);

    float translation_snap() const;
    float rotation_snap() const;
    float scale_snap() const;

    void set_translation_snap(float value);
    void set_rotation_snap(float value);
    void set_scale_snap(float value);

    bool enabled() const;
    void set_enabled(bool enabled);

    void toggle_enabled();
    void toggle_operation(ImGuizmo::OPERATION operation);

    static constexpr float default_translation_snap = 0.5f;
    static constexpr float default_rotation_snap = 15.0f;
    static constexpr float default_scale_snap = 0.1f;

    void reset_snap_settings();

  private:
    void handle_shortcuts();

    bool m_enabled = true;

    ImGuizmo::OPERATION m_operation = ImGuizmo::TRANSLATE;
    ImGuizmo::MODE m_mode = ImGuizmo::LOCAL;

    bool m_snapping_enabled = false;

    float m_translation_snap = default_translation_snap;
    float m_rotation_snap = default_rotation_snap;
    float m_scale_snap = default_scale_snap;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TRANSFORM_GIZMO_HPP
