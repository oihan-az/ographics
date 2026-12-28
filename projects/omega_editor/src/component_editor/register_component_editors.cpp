#include <omega_editor/component_editor/component_icons.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/component_editor/register_component_editors.hpp>

#include <omega_editor/component_editor/editors/orthogonal_camera_editor.hpp>
#include <omega_editor/component_editor/editors/perspective_camera_editor.hpp>
#include <omega_editor/component_editor/editors/transform_editor.hpp>

#include <omega_editor/icons/icons.hpp>

#include <omega_graphics/camera/camera.hpp>
#include <omega_scene/transform/transform.hpp>

namespace omega_editor
{

void register_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::Transform>(
        "Transform", [](omega::Transform& transform) { return edit_transform(transform); }, icons::draw_transform);

    registry.register_component<omega::PerspectiveCamera>("Perspective Camera", edit_perspective_camera,
                                                          icons::draw_perspective_camera, 3);
    registry.register_component<omega::OrthogonalCamera>("Orthographic Camera", edit_orthogonal_camera,
                                                         icons::draw_orthographic_camera, 3);
}

} // namespace omega_editor
