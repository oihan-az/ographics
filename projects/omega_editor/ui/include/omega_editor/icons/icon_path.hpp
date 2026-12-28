#ifndef OMEGA_EDITOR_UI_ICONS_ICON_PATH_HPP
#define OMEGA_EDITOR_UI_ICONS_ICON_PATH_HPP

#include <imgui.h>

namespace omega_editor::icons
{

struct IconPath
{
    ImDrawList* draw_list;
    ImVec2 origin;
    float scale;
    float thickness;
    ImU32 color;

    ImVec2 first{};
    ImVec2 last{};

    IconPath(ImDrawList* list, ImVec2 position, float size, ImU32 col)
        : draw_list(list), origin(position), scale(size / 24.0f), thickness(2.0f * scale), color(col)
    {
    }

    ImVec2 point(float x, float y) const { return {origin.x + x * scale, origin.y + y * scale}; }

    void move(float x, float y)
    {
        draw_list->PathClear();
        first = last = point(x, y);
        draw_list->PathLineTo(first);
    }

    void line(float x, float y)
    {
        last = point(x, y);
        draw_list->PathLineTo(last);
    }

    void bezier(float x1, float y1, float x2, float y2, float x3, float y3)
    {
        last = point(x3, y3);

        draw_list->PathBezierCubicCurveTo(point(x1, y1), point(x2, y2), last);
    }

    void stroke()
    {
        draw_list->PathStroke(color, 0, thickness);

        // Rounded line caps
        const float radius = thickness * 0.5f;

        draw_list->AddCircleFilled(first, radius, color, 8);

        draw_list->AddCircleFilled(last, radius, color, 8);
    }
};

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_UI_ICONS_ICON_PATH_HPP
