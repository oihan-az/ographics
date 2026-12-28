#include <omega_tone_mapping_editor/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

void draw_auto_exposure(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Exposure compensation dial
    draw_list->AddCircle(path.point(12, 12), 10 * path.scale, color, 32, path.thickness);
    path.move(5, 19);
    path.line(19, 5);
    path.stroke();

    path.move(5.5f, 8);
    path.line(10.5f, 8);
    path.stroke();
    path.move(8, 5.5f);
    path.line(8, 10.5f);
    path.stroke();

    path.move(13.5f, 16);
    path.line(18.5f, 16);
    path.stroke();
}

void draw_tone_mapping(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(3, 3);
    path.line(3, 21);
    path.line(21, 21);
    path.stroke();

    // Filmic curve with a soft toe and shoulder
    path.move(6, 17);
    path.bezier(14, 17, 10, 5, 21, 5);
    path.stroke();
}

} // namespace omega_editor::icons
