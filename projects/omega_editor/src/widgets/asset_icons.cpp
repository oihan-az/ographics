#include <omega_editor/widgets/asset_icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

void draw_mesh_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    path.move(12, 3);
    path.line(21, 8);
    path.line(21, 16);
    path.line(12, 21);
    path.line(3, 16);
    path.line(3, 8);
    path.line(12, 3);
    path.stroke();

    path.move(3, 8);
    path.line(12, 13);
    path.line(21, 8);
    path.move(12, 13);
    path.line(12, 21);
    path.move(3, 16);
    path.line(12, 13);
    path.line(12, 3);
    path.stroke();
}

void draw_texture_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    path.move(3, 5);
    path.line(21, 5);
    path.line(21, 19);
    path.line(3, 19);
    path.line(3, 5);
    path.stroke();

    path.move(3, 17);
    path.line(9, 11);
    path.line(13, 15);
    path.line(17, 12);
    path.line(21, 16);
    path.stroke();
    draw_list->AddCircleFilled({position.x + size * (16.0f / 24.0f), position.y + size * (9.0f / 24.0f)},
                               size * (1.0f / 24.0f), color);
}

void draw_info(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Circular outline
    draw_list->AddCircle(path.point(12.0f, 12.0f), 9.0f * path.scale, color, 32, path.thickness);

    // Information dot
    draw_list->AddCircleFilled(path.point(12.0f, 7.5f), 1.2f * path.scale, color, 12);

    // Information stem
    path.move(12.0f, 11.0f);
    path.line(12.0f, 16.5f);
    path.stroke();
}

void draw_list(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    constexpr float rows[] = {5.0f, 12.0f, 19.0f};

    for (float y : rows)
    {
        draw_list->AddRectFilled(path.point(3.0f, y - 1.5f), path.point(6.0f, y + 1.5f), color, 0.6f * path.scale);

        path.move(10.0f, y);
        path.line(21.0f, y);
        path.stroke();
    }
}

} // namespace omega_editor::icons
