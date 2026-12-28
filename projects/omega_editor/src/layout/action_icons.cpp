#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/icons/icon_path.hpp>
#include <algorithm>
#include <cmath>

namespace omega_editor::icons
{

void draw_plus(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(12.0f, 5.0f);
    path.line(12.0f, 19.0f);
    path.stroke();

    path.move(5.0f, 12.0f);
    path.line(19.0f, 12.0f);
    path.stroke();
}

void draw_rename(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Pencil silhouette
    path.move(3.0f, 21.0f);
    path.line(4.0f, 16.0f);
    path.line(17.0f, 3.0f);
    path.bezier(18.0f, 2.0f, 18.5f, 2.5f, 19.0f, 3.0f);
    path.line(21.0f, 5.0f);
    path.bezier(21.5f, 5.5f, 22.0f, 6.0f, 21.0f, 7.0f);
    path.line(8.0f, 20.0f);
    path.line(3.0f, 21.0f);
    path.stroke();

    // Pencil cap
    path.move(14.5f, 5.5f);
    path.line(18.5f, 9.5f);
    path.stroke();

    // Pencil tip
    path.move(4.0f, 16.0f);
    path.line(8.0f, 20.0f);
    path.stroke();
}

void draw_delete(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Lid
    path.move(3.0f, 6.0f);
    path.line(21.0f, 6.0f);
    path.stroke();

    // Handle
    path.move(8.0f, 6.0f);
    path.line(8.0f, 3.0f);
    path.line(16.0f, 3.0f);
    path.line(16.0f, 6.0f);
    path.stroke();

    // Container
    path.move(5.0f, 6.0f);
    path.line(6.0f, 19.0f);
    path.bezier(6.0f, 20.5f, 6.5f, 21.0f, 8.0f, 21.0f);
    path.line(16.0f, 21.0f);
    path.bezier(17.5f, 21.0f, 18.0f, 20.5f, 18.0f, 19.0f);
    path.line(19.0f, 6.0f);
    path.stroke();

    // Vertical details
    path.move(10.0f, 10.0f);
    path.line(10.0f, 17.0f);
    path.stroke();

    path.move(14.0f, 10.0f);
    path.line(14.0f, 17.0f);
    path.stroke();
}

void draw_delete_hierarchy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Hierarchy trunk
    path.move(4.0f, 3.0f);
    path.line(4.0f, 20.0f);
    path.line(8.0f, 20.0f);
    path.stroke();

    // First branch
    path.move(4.0f, 11.0f);
    path.line(8.0f, 11.0f);
    path.stroke();

    // First child
    draw_list->AddRect(path.point(8.0f, 8.0f), path.point(14.0f, 14.0f), color, path.scale, 0, path.thickness);

    // Second child
    draw_list->AddRect(path.point(8.0f, 17.0f), path.point(14.0f, 23.0f), color, path.scale, 0, path.thickness);

    // Deletion cross
    path.move(17.0f, 7.0f);
    path.line(22.0f, 13.0f);
    path.stroke();

    path.move(22.0f, 7.0f);
    path.line(17.0f, 13.0f);
    path.stroke();
}

void draw_grid(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    constexpr float cell_size = 7.0f;
    constexpr float spacing = 4.0f;

    for (int row = 0; row < 2; ++row)
    {
        for (int column = 0; column < 2; ++column)
        {
            const float x = 3.0f + column * (cell_size + spacing);
            const float y = 3.0f + row * (cell_size + spacing);

            draw_list->AddRect(path.point(x, y), path.point(x + cell_size, y + cell_size), color, 1.0f * path.scale,
                               ImDrawFlags_None, path.thickness);
        }
    }
}

void draw_settings(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    constexpr float step = 6.2831853f / 8.0f;
    draw_list->PathClear();

    for (int tooth = 0; tooth < 8; ++tooth)
    {
        const float angle = static_cast<float>(tooth) * step;
        for (int corner = 0; corner < 4; ++corner)
        {
            constexpr float offsets[] = {-0.33f, -0.21f, 0.21f, 0.33f};
            const float direction = angle + offsets[corner];
            const float radius = corner == 0 || corner == 3 ? 8.0f : 10.5f;
            draw_list->PathLineTo(
                path.point(12.0f + radius * std::cos(direction), 12.0f + radius * std::sin(direction)));
        }
    }

    draw_list->PathStroke(color, ImDrawFlags_Closed, path.thickness);
    draw_list->AddCircle(path.point(12.0f, 12.0f), 3.2f * path.scale, color, 0, path.thickness);
}

void draw_history(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Counterclockwise arrow around a clock
    path.move(4, 9);
    path.bezier(5.5f, 4.5f, 10.2f, 2.2f, 15, 3.8f);
    path.bezier(19.8f, 5.4f, 22.2f, 10.4f, 20.5f, 15);
    path.bezier(18.9f, 19.7f, 13.9f, 22.1f, 9.3f, 20.5f);
    path.bezier(6.7f, 19.6f, 5.3f, 18.1f, 4.3f, 16);
    path.stroke();

    path.move(3, 3);
    path.line(4, 9);
    path.line(10, 8);
    path.stroke();

    path.move(12, 7);
    path.line(12, 12);
    path.line(15.5f, 14.5f);
    path.stroke();
}

void draw_open_folder(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(3, 19);
    path.line(3, 5);
    path.line(9, 5);
    path.line(12, 8);
    path.line(19, 8);
    path.line(19, 10);
    path.stroke();

    path.move(3, 19);
    path.line(7, 11);
    path.line(22, 11);
    path.line(18, 19);
    path.line(3, 19);
    path.stroke();
}

void draw_copy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(15, 4);
    path.line(4, 4);
    path.line(4, 15);
    path.stroke();

    draw_list->AddRect(path.point(8, 8), path.point(20, 20), color, 2.0f * path.scale, 0, path.thickness);
}

void draw_save(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(4, 3);
    path.line(17, 3);
    path.line(21, 7);
    path.line(21, 21);
    path.line(4, 21);
    path.line(4, 3);
    path.stroke();

    draw_list->AddRect(path.point(8, 3), path.point(16, 10), color, 0.0f, 0, path.thickness);
    draw_list->AddRect(path.point(8, 14), path.point(17, 21), color, 0.0f, 0, path.thickness);
}

void draw_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Camera body
    path.move(3.0f, 7.0f);
    path.line(21.0f, 7.0f);
    path.line(21.0f, 20.0f);
    path.line(3.0f, 20.0f);
    path.line(3.0f, 7.0f);
    path.stroke();

    // Top housing
    path.move(7.0f, 7.0f);
    path.line(9.4f, 4.4f);
    path.line(15.6f, 4.4f);
    path.line(18.0f, 7.0f);
    path.stroke();

    // Lens
    draw_list->AddCircle(path.point(12.0f, 13.2f), 4.0f * path.scale, color, 32, path.thickness);
}

void draw_entity(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Outer silhouette
    path.move(12.0f, 2.5f);
    path.line(21.0f, 7.5f);
    path.line(21.0f, 16.5f);
    path.line(12.0f, 21.5f);
    path.line(3.0f, 16.5f);
    path.line(3.0f, 7.5f);
    path.line(12.0f, 2.5f);
    path.stroke();

    // Top face
    path.move(3.0f, 7.5f);
    path.line(12.0f, 12.5f);
    path.line(21.0f, 7.5f);
    path.stroke();

    // Vertical edge
    path.move(12.0f, 12.5f);
    path.line(12.0f, 21.5f);
    path.stroke();
}

void draw_prefab(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const auto point = [=](float x, float y)
    {
        return ImVec2(position.x + x * size, position.y + y * size);
    };
    const float stroke = std::max(1.0f, size * 0.075f);
    draw_list->AddLine(point(0.13f, 0.18f), point(0.64f, 0.18f), color, stroke);
    draw_list->AddLine(point(0.13f, 0.18f), point(0.13f, 0.67f), color, stroke);
    draw_list->AddLine(point(0.13f, 0.67f), point(0.36f, 0.67f), color, stroke);
    draw_list->AddLine(point(0.64f, 0.18f), point(0.64f, 0.39f), color, stroke);
    draw_list->AddRect(point(0.36f, 0.39f), point(0.88f, 0.89f), color, size * 0.10f, 0, stroke);
    draw_list->AddLine(point(0.50f, 0.64f), point(0.74f, 0.64f), color, stroke);
}

} // namespace omega_editor::icons
