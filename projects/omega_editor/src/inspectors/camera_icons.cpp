#include <omega_editor/inspectors/camera_icons.hpp>

namespace omega_editor::icons
{

void draw_navigation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float scale = size / 24.0f;

    const auto point = [&](float x, float y)
    {
        return ImVec2(position.x + x * scale, position.y + y * scale);
    };

    const ImVec2 outline[] = {point(21.0f, 3.0f), point(14.0f, 21.0f), point(10.0f, 14.0f), point(3.0f, 10.0f)};

    const float thickness = 1.8f * scale;

    draw_list->AddPolyline(outline, 4, color, ImDrawFlags_Closed, thickness);

    draw_list->AddLine(point(10.0f, 14.0f), point(21.0f, 3.0f), color, thickness);
}

void draw_keyboard(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float scale = size / 24.0f;

    const auto point = [&](float x, float y)
    {
        return ImVec2(position.x + x * scale, position.y + y * scale);
    };

    const float thickness = 1.8f * scale;

    draw_list->AddRect(point(2.0f, 5.0f), point(22.0f, 19.0f), color, 2.0f * scale, 0, thickness);

    for (int row = 0; row < 2; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            draw_list->AddCircleFilled(point(6.0f + column * 4.0f, 9.0f + row * 3.5f), scale, color);
        }
    }

    draw_list->AddLine(point(8.0f, 16.0f), point(16.0f, 16.0f), color, thickness);
}

} // namespace omega_editor::icons
