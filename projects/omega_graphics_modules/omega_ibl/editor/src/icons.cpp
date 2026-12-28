#include <omega_ibl_editor/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

void draw_ibl(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Reflective sphere with a curved horizon and sky highlight
    draw_list->AddCircle(path.point(12, 12), 10 * path.scale, color, 32, path.thickness);
    path.move(2, 12);
    path.bezier(7, 16, 17, 16, 22, 12);
    path.stroke();

    path.move(6.5f, 10);
    path.bezier(7, 8, 8, 7, 10, 6.5f);
    path.stroke();
}

} // namespace omega_editor::icons
