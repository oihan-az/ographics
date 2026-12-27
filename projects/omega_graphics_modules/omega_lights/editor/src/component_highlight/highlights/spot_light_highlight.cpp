#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_lights_editor/component_highlight/highlights/spot_light_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <omega_lights/lighting/spot_light.hpp>

#include <glm/geometric.hpp>

#include <cmath>

namespace omega_editor
{

void highlight_spot_light(const omega::SpotLight& light, ComponentHighlightContext& context)
{
    const omega::Vector3 origin = context.position();

    const omega::Vector3 direction = context.forward();

    const float length_squared = glm::dot(direction, direction);

    if (!std::isfinite(length_squared) || length_squared <= 1e-12f || !std::isfinite(light.range) ||
        light.range <= 0.0f)
    {
        return;
    }

    const omega::Vector3 forward = direction / std::sqrt(length_squared);

    const bool perspective = context.view_camera_type == omega::CameraType::Perspective;

    // Outer influence boundary
    context.draw.view_spherical_cone(origin, forward, light.range, light.outer_angle * 0.5f, context.view_position,
                                     context.view_forward, perspective, context.color, true);

    // Inner full-intensity boundary
    if (light.inner_angle < light.outer_angle)
    {
        omega::Vector4 inner_color = context.color;

        inner_color.w *= 0.5f;

        context.draw.view_spherical_cone(origin, forward, light.range, light.inner_angle * 0.5f, context.view_position,
                                         context.view_forward, perspective, inner_color, false);
    }

    // Central direction
    omega::Vector4 axis_color = context.color;

    axis_color.w *= 0.4f;

    context.draw.line(origin, origin + forward * light.range, axis_color);
}

} // namespace omega_editor
