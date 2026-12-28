#include <omega_lights_editor/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>
#include <cmath>

namespace omega_editor::icons
{

void draw_directional_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Sun body
    draw_list->AddCircle(path.point(8, 8), 3.6f * path.scale, color, 24, path.thickness);

    // Upper ray
    path.move(8, 1.8f);
    path.line(8, 2.4f);
    path.stroke();

    // Left ray
    path.move(1.8f, 8);
    path.line(2.4f, 8);
    path.stroke();

    // Upper-left ray
    path.move(3.2f, 3.2f);
    path.line(4, 4);
    path.stroke();

    // Upper-right ray
    path.move(12, 4);
    path.line(12.8f, 3.2f);
    path.stroke();

    // Lower-left ray
    path.move(3.2f, 12.8f);
    path.line(4, 12);
    path.stroke();

    // Light direction
    path.move(12, 12);
    path.line(21, 21);
    path.stroke();

    // Arrowhead
    path.move(15, 21);
    path.line(21, 21);
    path.line(21, 15);
    path.stroke();
}

void draw_spot_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Light source
    draw_list->AddCircle(path.point(12, 4), 2.0f * path.scale, color, 16, path.thickness);

    // Cone silhouette
    path.move(10.5f, 6);
    path.line(4, 19);

    path.bezier(7, 22, 17, 22, 20, 19);

    path.line(13.5f, 6);
    path.stroke();

    // Back of the elliptical cone base
    path.move(4, 19);

    path.bezier(7, 16, 17, 16, 20, 19);

    path.stroke();
}

void draw_point_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Light source
    draw_list->AddCircle(path.point(12, 12), 4.0f * path.scale, color, 24, path.thickness);

    // Radial emission
    constexpr int ray_count = 8;
    constexpr float two_pi = 6.28318530718f;

    for (int i = 0; i < ray_count; ++i)
    {
        const float angle = two_pi * static_cast<float>(i) / static_cast<float>(ray_count);

        const float x = std::cos(angle);
        const float y = std::sin(angle);

        path.move(12.0f + x * 7.0f, 12.0f + y * 7.0f);

        path.line(12.0f + x * 10.0f, 12.0f + y * 10.0f);

        path.stroke();
    }
}

} // namespace omega_editor::icons
