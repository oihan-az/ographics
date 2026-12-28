#include <omega_editor/component_editor/component_icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

void draw_perspective_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    const ImU32 alpha = (color >> IM_COL32_A_SHIFT) & 0xFF;

    const ImU32 hidden_color = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * 0.28f) << IM_COL32_A_SHIFT);

    IconPath hidden(draw_list, position, size, hidden_color);

    // Hidden edges
    hidden.move(3, 16);
    hidden.line(13, 14);
    hidden.stroke();

    hidden.move(13, 2);
    hidden.line(13, 14);
    hidden.line(21, 18);
    hidden.stroke();

    // Outer silhouette
    path.move(3, 10);
    path.line(13, 2);
    path.line(21, 6);
    path.line(21, 18);
    path.line(7, 18);
    path.stroke();

    // Upper longitudinal edge
    path.move(7, 12);
    path.line(21, 6);
    path.stroke();

    // Near clipping plane
    path.move(3, 10);
    path.line(7, 12);
    path.line(7, 18);
    path.line(3, 16);
    path.line(3, 10);
    path.stroke();
}

void draw_orthographic_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    const ImU32 alpha = (color >> IM_COL32_A_SHIFT) & 0xFF;

    const ImU32 hidden_color = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * 0.28f) << IM_COL32_A_SHIFT);

    IconPath hidden(draw_list, position, size, hidden_color);

    // Hidden edges
    hidden.move(3, 17);
    hidden.line(15, 11);
    hidden.stroke();

    hidden.move(15, 3);
    hidden.line(15, 11);
    hidden.line(21, 14);
    hidden.stroke();

    // Outer silhouette
    path.move(3, 9);
    path.line(15, 3);
    path.line(21, 6);
    path.line(21, 14);
    path.line(9, 20);
    path.stroke();

    // Upper longitudinal edge
    path.move(9, 12);
    path.line(21, 6);
    path.stroke();

    // Near clipping plane
    path.move(3, 9);
    path.line(9, 12);
    path.line(9, 20);
    path.line(3, 17);
    path.line(3, 9);
    path.stroke();
}

void draw_transform(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Central object
    draw_list->AddRect(path.point(8, 8), path.point(16, 16), color, path.scale, 0, path.thickness);

    // Up
    path.move(12, 8);
    path.line(12, 2);
    path.stroke();

    path.move(9, 5);
    path.line(12, 2);
    path.line(15, 5);
    path.stroke();

    // Right
    path.move(16, 12);
    path.line(22, 12);
    path.stroke();

    path.move(19, 9);
    path.line(22, 12);
    path.line(19, 15);
    path.stroke();

    // Down
    path.move(12, 16);
    path.line(12, 22);
    path.stroke();

    path.move(9, 19);
    path.line(12, 22);
    path.line(15, 19);
    path.stroke();

    // Left
    path.move(8, 12);
    path.line(2, 12);
    path.stroke();

    path.move(5, 9);
    path.line(2, 12);
    path.line(5, 15);
    path.stroke();
}

} // namespace omega_editor::icons
