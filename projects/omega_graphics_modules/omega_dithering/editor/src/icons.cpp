#include <omega_dithering_editor/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

void draw_dithering(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const IconPath path(draw_list, position, size, color);

    // Staggered samples grow denser from left to right
    for (int column = 0; column < 5; ++column)
    {
        const float x = 4.0f + 4.0f * column;
        const float radius = 0.9f + 0.2f * column;
        for (int row = column % 2; row < 9; row += 2)
        {
            const float y = 4.0f + 2.0f * row;
            draw_list->AddRectFilled(path.point(x - radius, y - radius), path.point(x + radius, y + radius), color);
        }
    }
}

} // namespace omega_editor::icons
