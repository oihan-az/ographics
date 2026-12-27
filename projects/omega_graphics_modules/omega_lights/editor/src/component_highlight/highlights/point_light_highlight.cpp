#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_lights_editor/component_highlight/highlights/point_light_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <omega_lights/lighting/point_light.hpp>

namespace omega_editor
{

void highlight_point_light(const omega::PointLight& light, ComponentHighlightContext& context)
{
    context.draw.view_sphere(context.position(), light.range, context.view_position, context.view_forward,
                             context.view_camera_type == omega::CameraType::Perspective, context.color);
}

} // namespace omega_editor
