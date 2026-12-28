#include <omega_editor/icons/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>
#include <initializer_list>

namespace omega_editor::icons
{

void draw_disclosure(ImDrawList* draw_list, ImVec2 position, float size, bool opened, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    if (opened)
    {
        path.move(6, 9);
        path.line(12, 15);
        path.line(18, 9);
    }
    else
    {
        path.move(9, 6);
        path.line(15, 12);
        path.line(9, 18);
    }

    path.stroke();
}

void draw_close(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(6, 6);
    path.line(18, 18);
    path.stroke();

    path.move(18, 6);
    path.line(6, 18);
    path.stroke();
}

void draw_warning(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Rounded triangular outline
    path.move(10.3f, 3.8f);

    path.bezier(11.1f, 2.0f, 12.9f, 2.0f, 13.7f, 3.8f);

    path.line(22.0f, 18.0f);

    path.bezier(23.0f, 19.8f, 22.0f, 21.0f, 20.0f, 21.0f);

    path.line(4.0f, 21.0f);

    path.bezier(2.0f, 21.0f, 1.0f, 19.8f, 2.0f, 18.0f);

    path.line(10.3f, 3.8f);
    path.stroke();

    // Exclamation mark
    path.move(12.0f, 9.0f);
    path.line(12.0f, 13.5f);
    path.stroke();

    // Exclamation mark dot
    draw_list->AddCircleFilled(path.point(12.0f, 17.0f), 1.1f * path.scale, color, 12);
}

void draw_reset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Circular arrow
    path.move(4.0f, 9.0f);

    path.bezier(5.3f, 5.2f, 9.0f, 2.8f, 13.0f, 3.5f);
    path.bezier(18.0f, 4.0f, 21.0f, 8.0f, 20.5f, 13.0f);
    path.bezier(20.0f, 18.0f, 15.8f, 21.0f, 11.0f, 20.5f);
    path.bezier(7.5f, 20.2f, 4.5f, 17.8f, 3.8f, 14.5f);

    path.stroke();

    // Arrow head
    path.move(3.5f, 3.5f);
    path.line(4.0f, 9.0f);
    path.line(9.5f, 8.5f);
    path.stroke();
}

void draw_material_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const ImVec2 center{position.x + size * 0.5f, position.y + size * 0.5f};
    draw_list->AddCircle(center, size * (9.0f / 24.0f), color, 0, size * (1.5f / 24.0f));
    draw_list->AddCircleFilled({position.x + size * (9.0f / 24.0f), position.y + size * (8.0f / 24.0f)},
                               size * (1.4f / 24.0f), color);

    IconPath path(draw_list, position, size, color);
    path.move(5, 15);
    path.line(9, 17);
    path.line(14, 17);
    path.line(19, 14);
    path.stroke();
}

void draw_default_component(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Component body
    path.move(7, 5);
    path.line(17, 5);
    path.bezier(18.1f, 5, 19, 5.9f, 19, 7);

    path.line(19, 17);
    path.bezier(19, 18.1f, 18.1f, 19, 17, 19);

    path.line(7, 19);
    path.bezier(5.9f, 19, 5, 18.1f, 5, 17);

    path.line(5, 7);
    path.bezier(5, 5.9f, 5.9f, 5, 7, 5);
    path.stroke();

    // Top and bottom connectors
    for (float x : {9.0f, 15.0f})
    {
        path.move(x, 2);
        path.line(x, 5);
        path.stroke();

        path.move(x, 19);
        path.line(x, 22);
        path.stroke();
    }

    // Left and right connectors
    for (float y : {9.0f, 15.0f})
    {
        path.move(2, y);
        path.line(5, y);
        path.stroke();

        path.move(19, y);
        path.line(22, y);
        path.stroke();
    }
}

void draw_model(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Material sphere
    draw_list->AddCircle(path.point(12, 12), 9.0f * path.scale, color, 32, path.thickness);

    // Surface curvature
    path.move(8, 5);
    path.bezier(5, 9, 5, 15, 9, 19);
    path.stroke();

    // Specular highlight
    path.move(14, 6);
    path.line(14, 12);
    path.stroke();

    path.move(11, 9);
    path.line(17, 9);
    path.stroke();

    // Secondary highlight
    draw_list->AddCircleFilled(path.point(16.5f, 14), 0.9f * path.scale, color, 12);
}

void draw_atmosphere(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    const ImU32 alpha = (color >> IM_COL32_A_SHIFT) & 0xFF;

    const ImU32 fill_color = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * 0.12f) << IM_COL32_A_SHIFT);

    // Subtle planetary surface fill
    draw_list->PathClear();

    draw_list->PathArcTo(path.point(12, 21), 10.0f * path.scale, 3.14159265359f, 6.28318530718f, 32);

    draw_list->PathFillConvex(fill_color);

    // Planetary horizon
    path.move(2, 21);

    path.bezier(2, 15.477f, 6.477f, 11, 12, 11);

    path.bezier(17.523f, 11, 22, 15.477f, 22, 21);

    path.line(2, 21);
    path.stroke();

    // Lower atmospheric layer
    path.move(4, 13);

    path.bezier(7, 5, 17, 5, 20, 13);

    path.stroke();

    // Upper atmospheric layer
    path.move(2, 10);

    path.bezier(6, 0, 18, 0, 22, 10);

    path.stroke();
}

} // namespace omega_editor::icons
