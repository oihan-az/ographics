#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_lights_editor/component_highlight/highlights/directional_light_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <omega_lights/lighting/directional_light.hpp>

#include <glm/geometric.hpp>

#include <cmath>
#include <numbers>

namespace omega_editor
{

void highlight_directional_light(const omega::DirectionalLight&, ComponentHighlightContext& context)
{
    // All dimensions are expressed in displayed pixels
    constexpr float sun_radius = 9.0f;

    constexpr float ray_start = 13.0f;
    constexpr float ray_end = 17.0f;

    constexpr float arrow_length = 52.0f;
    constexpr float arrow_head_length = 10.0f;

    constexpr uint32_t ray_count = 8;

    const omega::Vector3 origin = context.position();

    const omega::Vector3 pixel_right = context.view_pixel_right;

    const omega::Vector3 pixel_up = context.view_pixel_up;

    const float right_length_squared = glm::dot(pixel_right, pixel_right);

    const float up_length_squared = glm::dot(pixel_up, pixel_up);

    if (!std::isfinite(right_length_squared) || !std::isfinite(up_length_squared) || right_length_squared <= 0.0f ||
        up_length_squared <= 0.0f)
    {
        return;
    }

    // Camera-facing sun disk
    //
    // The axes represent one displayed pixel,
    // so the radius is expressed directly in pixels
    context.draw.circle(origin, pixel_right, pixel_up, sun_radius, context.color, 48);

    // Radial sun rays
    constexpr float tau = 2.0f * std::numbers::pi_v<float>;

    for (uint32_t i = 0; i < ray_count; ++i)
    {
        const float angle = tau * static_cast<float>(i) / static_cast<float>(ray_count);

        const omega::Vector3 radial = pixel_right * std::cos(angle) + pixel_up * std::sin(angle);

        context.draw.line(origin + radial * ray_start, origin + radial * ray_end, context.color);
    }

    // Actual world-space direction
    const omega::Vector3 direction = context.forward();

    const float direction_length_squared = glm::dot(direction, direction);

    if (!std::isfinite(direction_length_squared) || direction_length_squared <= 1e-12f)
    {
        return;
    }

    const omega::Vector3 forward = direction / std::sqrt(direction_length_squared);

    const float world_units_per_pixel = std::sqrt(up_length_squared);

    const float world_arrow_length = arrow_length * world_units_per_pixel;

    const float world_head_length = arrow_head_length * world_units_per_pixel;

    context.draw.arrow(origin, origin + forward * world_arrow_length, world_head_length, context.color);
}

} // namespace omega_editor
