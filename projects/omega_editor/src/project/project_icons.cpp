#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/icons/icon_path.hpp>
#include <initializer_list>

namespace omega_editor::icons
{

namespace
{

void draw_pushpin(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color, bool filled)
{
    IconPath path(draw_list, position, size, color);

    // Tilted pushpin with a wide head, narrow shaft and pointed needle
    path.move(15, 2);
    path.line(22, 9);
    path.line(19, 10);
    path.line(15, 14);
    path.line(15, 18);
    path.line(6, 9);
    path.line(10, 9);
    path.line(14, 5);

    if (filled)
        draw_list->PathFillConcave(color);
    else
        draw_list->PathStroke(color, ImDrawFlags_Closed, path.thickness);

    path.move(10.5f, 13.5f);
    path.line(3, 21);
    path.stroke();
}

} // namespace

void draw_pipeline(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    draw_list->AddLine(path.point(6, 12), path.point(10, 12), color, path.thickness);
    draw_list->AddLine(path.point(14, 12), path.point(18, 12), color, path.thickness);
    for (const float x : {2.0f, 10.0f, 18.0f})
        draw_list->AddRect(path.point(x, 8), path.point(x + 4, 16), color, path.scale, 0, path.thickness);
}

void draw_module(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    const ImVec2 vertices[] = {path.point(12, 2),  path.point(21, 7), path.point(21, 17),
                               path.point(12, 22), path.point(3, 17), path.point(3, 7)};
    draw_list->AddPolyline(vertices, 6, color, ImDrawFlags_Closed, path.thickness);
    draw_list->AddLine(vertices[5], path.point(12, 12), color, path.thickness);
    draw_list->AddLine(vertices[1], path.point(12, 12), color, path.thickness);
    draw_list->AddLine(vertices[3], path.point(12, 12), color, path.thickness);
}

void draw_lock(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);
    draw_list->AddRect(path.point(5, 10), path.point(19, 21), color, 2.0f * path.scale, 0, path.thickness);
    path.move(8, 10);
    path.line(8, 7);
    path.bezier(8, 2, 16, 2, 16, 7);
    path.line(16, 10);
    draw_list->PathStroke(color, 0, path.thickness);
}

void draw_pin(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_pushpin(draw_list, position, size, color, false);
}

void draw_pin_filled(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_pushpin(draw_list, position, size, color, true);
}

} // namespace omega_editor::icons
