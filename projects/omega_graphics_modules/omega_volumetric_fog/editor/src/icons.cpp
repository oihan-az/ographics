#include <omega_volumetric_fog_editor/icons.hpp>

namespace omega_editor::icons
{

void draw_volumetric_fog(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float scale = size / 24.0f;
    const float thickness = 1.6f * scale;

    const auto point = [&](float x, float y)
    {
        return ImVec2(position.x + x * scale, position.y + y * scale);
    };

    // Cloud outline
    draw_list->PathLineTo(point(4.0f, 10.0f));

    draw_list->PathBezierCubicCurveTo(point(0.5f, 10.0f), point(1.0f, 5.0f), point(5.0f, 5.0f));

    draw_list->PathBezierCubicCurveTo(point(5.0f, 0.0f), point(13.0f, 0.0f), point(14.0f, 5.0f));

    draw_list->PathBezierCubicCurveTo(point(20.0f, 2.0f), point(24.0f, 10.0f), point(19.0f, 10.0f));

    draw_list->PathStroke(color, ImDrawFlags_None, thickness);

    // Staggered fog layers
    constexpr float layers[][3] = {
        {3.0f, 15.0f, 13.0f}, {18.0f, 22.0f, 13.0f}, {2.0f, 7.0f, 17.0f}, {10.0f, 21.0f, 17.0f}, {5.0f, 18.0f, 21.0f}};

    for (const auto& layer : layers)
    {
        const ImVec2 start = point(layer[0], layer[2]);
        const ImVec2 end = point(layer[1], layer[2]);

        draw_list->AddLine(start, end, color, thickness);

        // Rounded endpoints
        draw_list->AddCircleFilled(start, thickness * 0.5f, color);

        draw_list->AddCircleFilled(end, thickness * 0.5f, color);
    }
}

} // namespace omega_editor::icons
