#include <omega_editor/icons/icons.hpp>

#include <algorithm>
#include <cmath>

namespace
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

namespace omega_editor::icons
{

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

void draw_pin(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_pushpin(draw_list, position, size, color, false);
}

void draw_pin_filled(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_pushpin(draw_list, position, size, color, true);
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

void draw_copy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    path.move(15, 4);
    path.line(4, 4);
    path.line(4, 15);
    path.stroke();

    draw_list->AddRect(path.point(8, 8), path.point(20, 20), color, 2.0f * path.scale, 0, path.thickness);
}

void draw_omega(ImDrawList* draw_list, ImVec2 position, float size)
{
    // Original logo colors
    constexpr ImU32 gear_color = IM_COL32(129, 136, 149, 255);
    constexpr ImU32 omega_color = IM_COL32(250, 189, 73, 255);

    const float scale = size / 24.0f;

    // Gear geometry
    static const ImVec2 gear[] = {
        {1.64f, 10.91f},  {3.28f, 10.71f},  {3.65f, 10.54f},  {4.52f, 8.90f},   {4.52f, 8.70f},   {3.58f, 7.22f},
        {3.52f, 6.79f},   {5.49f, 4.81f},   {5.93f, 4.77f},   {7.47f, 5.95f},   {7.84f, 6.08f},   {9.69f, 5.31f},
        {10.36f, 3.10f},  {10.62f, 3.00f},  {13.44f, 3.00f},  {13.81f, 3.33f},  {14.25f, 5.11f},  {14.41f, 5.38f},
        {16.36f, 6.08f},  {18.07f, 4.84f},  {18.44f, 4.77f},  {20.45f, 6.72f},  {20.52f, 7.05f},  {19.51f, 8.66f},
        {19.51f, 8.93f},  {20.45f, 10.61f}, {22.36f, 10.91f}, {22.66f, 11.11f}, {23.00f, 13.83f}, {22.80f, 14.10f},
        {21.02f, 14.87f}, {20.62f, 16.81f}, {20.48f, 16.95f}, {19.28f, 16.95f}, {19.21f, 16.68f}, {19.55f, 15.24f},
        {19.55f, 13.56f}, {19.21f, 12.08f}, {18.54f, 10.61f}, {17.80f, 9.57f},  {16.43f, 8.29f},  {14.95f, 7.46f},
        {13.07f, 6.92f},  {11.26f, 6.89f},  {9.35f, 7.36f},   {7.71f, 8.23f},   {6.23f, 9.57f},   {5.12f, 11.31f},
        {4.62f, 12.79f},  {4.45f, 14.80f},  {4.82f, 16.71f},  {4.69f, 16.98f},  {3.48f, 16.91f},  {3.01f, 14.90f},
        {1.07f, 13.96f},  {1.00f, 13.59f},  {1.30f, 11.18f}};

    // Omega geometry
    static const ImVec2 omega[] = {
        {7.71f, 9.77f},   {8.68f, 9.07f},   {9.62f, 8.60f},   {11.20f, 8.19f},  {12.54f, 8.16f},  {13.81f, 8.39f},
        {15.09f, 8.93f},  {15.96f, 9.50f},  {16.96f, 10.47f}, {17.73f, 11.61f}, {18.20f, 12.79f}, {18.44f, 14.06f},
        {18.34f, 15.61f}, {17.97f, 16.75f}, {17.23f, 17.99f}, {16.23f, 19.03f}, {19.71f, 19.06f}, {19.85f, 19.19f},
        {20.08f, 20.94f}, {13.68f, 21.00f}, {13.54f, 20.87f}, {13.58f, 19.23f}, {14.18f, 18.82f}, {15.05f, 17.92f},
        {15.96f, 16.28f}, {16.23f, 15.14f}, {16.19f, 13.73f}, {15.66f, 12.22f}, {14.68f, 11.04f}, {13.95f, 10.54f},
        {13.11f, 10.21f}, {11.63f, 10.07f}, {10.09f, 10.54f}, {8.78f, 11.61f},  {8.04f, 12.82f},  {7.74f, 14.03f},
        {7.88f, 15.81f},  {8.45f, 17.18f},  {9.35f, 18.36f},  {10.46f, 19.29f}, {10.42f, 20.90f}, {10.32f, 21.00f},
        {3.95f, 20.97f},  {3.92f, 20.50f},  {4.25f, 19.06f},  {7.77f, 19.03f},  {6.97f, 18.25f},  {6.33f, 17.38f},
        {5.83f, 16.31f},  {5.56f, 15.20f},  {5.53f, 14.10f},  {5.73f, 12.92f},  {6.03f, 12.05f},  {6.77f, 10.78f}};

    const auto draw_shape = [&](const auto& points, ImU32 color)
    {
        draw_list->PathClear();

        for (const ImVec2& point : points)
        {
            draw_list->PathLineTo(ImVec2(position.x + point.x * scale, position.y + point.y * scale));
        }

        draw_list->PathFillConcave(color);
    };

    draw_shape(gear, gear_color);
    draw_shape(omega, omega_color);
}

void draw_fullscreen(ImDrawList* draw, ImVec2 center, bool fullscreen, ImU32 color)
{
    constexpr float size = 18.0f;

    const ImVec2 origin{center.x - size * 0.5f, center.y - size * 0.5f};

    IconPath path(draw, origin, size, color);

    if (!fullscreen)
    {
        // Maximize: expand toward the four corners

        // Top-left
        path.move(8, 3);
        path.line(3, 3);
        path.line(3, 8);
        path.stroke();

        // Top-right
        path.move(16, 3);
        path.line(21, 3);
        path.line(21, 8);
        path.stroke();

        // Bottom-left
        path.move(3, 16);
        path.line(3, 21);
        path.line(8, 21);
        path.stroke();

        // Bottom-right
        path.move(16, 21);
        path.line(21, 21);
        path.line(21, 16);
        path.stroke();
    }
    else
    {
        // Minimize: contract toward the center

        // Top-left
        path.move(3, 8);
        path.line(8, 8);
        path.line(8, 3);
        path.stroke();

        // Top-right
        path.move(16, 3);
        path.line(16, 8);
        path.line(21, 8);
        path.stroke();

        // Bottom-left
        path.move(3, 16);
        path.line(8, 16);
        path.line(8, 21);
        path.stroke();

        // Bottom-right
        path.move(16, 21);
        path.line(16, 16);
        path.line(21, 16);
        path.stroke();
    }
}

void draw_chevron(ImDrawList* draw, ImVec2 center, bool down, ImU32 color)
{
    constexpr float size = 16.0f;

    const ImVec2 origin{center.x - size * 0.5f, center.y - size * 0.5f};

    IconPath path(draw, origin, size, color);

    if (down)
    {
        // Chevron Down
        path.move(6, 9);
        path.line(12, 15);
        path.line(18, 9);
    }
    else
    {
        // Chevron Up
        path.move(18, 15);
        path.line(12, 9);
        path.line(6, 15);
    }

    path.stroke();
}

void draw_minimize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_list->AddLine(ImVec2(position.x + size * 0.20f, position.y + size * 0.50f),
                       ImVec2(position.x + size * 0.80f, position.y + size * 0.50f), color, 1.2f);
}

void draw_maximize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_list->AddRect(ImVec2(position.x + size * 0.20f, position.y + size * 0.20f),
                       ImVec2(position.x + size * 0.80f, position.y + size * 0.80f), color, 0.0f, 0, 1.2f);
}

void draw_restore(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float x = position.x;
    const float y = position.y;

    constexpr float thickness = 1.2f;

    // Front window
    draw_list->AddRect(ImVec2(x + size * 0.15f, y + size * 0.35f), ImVec2(x + size * 0.65f, y + size * 0.85f), color,
                       0.0f, 0, thickness);

    // Back window
    const ImVec2 points[]{ImVec2(x + size * 0.35f, y + size * 0.35f), ImVec2(x + size * 0.35f, y + size * 0.15f),
                          ImVec2(x + size * 0.85f, y + size * 0.15f), ImVec2(x + size * 0.85f, y + size * 0.65f),
                          ImVec2(x + size * 0.65f, y + size * 0.65f)};

    draw_list->AddPolyline(points, 5, color, 0, thickness);
}

void draw_expanded_view(ImDrawList* draw, ImVec2 center, bool expanded, ImU32 color)
{
    constexpr float size = 18.0f;

    const ImVec2 origin{center.x - size * 0.5f, center.y - size * 0.5f};

    IconPath path(draw, origin, size, color);

    // Application outline
    path.move(3, 4);
    path.line(21, 4);
    path.line(21, 20);
    path.line(3, 20);
    path.line(3, 4);
    path.stroke();

    // Main menu bar
    path.move(3, 8);
    path.line(21, 8);
    path.stroke();

    // Show the workspace layout when the action
    // will restore the editor panels
    if (expanded)
    {
        path.move(8, 8);
        path.line(8, 16);
        path.stroke();

        path.move(16, 8);
        path.line(16, 16);
        path.stroke();

        path.move(3, 16);
        path.line(21, 16);
        path.stroke();
    }
}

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

void draw_search(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    draw_list->AddCircle(path.point(10.5f, 10.5f), 6.5f * path.scale, color, 24, path.thickness);

    path.move(15.2f, 15.2f);
    path.line(21.0f, 21.0f);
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

void draw_overlays(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    const float radius = 7.5f * path.scale;

    const ImVec2 first = path.point(9.0f, 9.0f);
    const ImVec2 second = path.point(15.0f, 15.0f);

    draw_list->AddCircle(first, radius, color, 32, path.thickness);

    draw_list->AddCircle(second, radius, color, 32, path.thickness);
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

void draw_translate(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Main vertical and horizontal axes
    path.move(5, 3);
    path.line(5, 19);
    path.line(21, 19);
    path.stroke();

    // Depth axis
    path.move(5, 19);
    path.line(11, 13);
    path.stroke();

    // Vertical arrowhead
    path.move(2, 6);
    path.line(5, 3);
    path.line(8, 6);
    path.stroke();

    // Horizontal arrowhead
    path.move(18, 16);
    path.line(21, 19);
    path.line(18, 22);
    path.stroke();
}

void draw_rotate(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Vertical elliptical orbit
    path.move(16.472f, 7.528f);

    path.bezier(15.313f, 2.891f, 12.574f, 0.795f, 10.163f, 2.699f);

    path.bezier(7.752f, 4.604f, 6.469f, 9.878f, 7.207f, 14.848f);

    path.bezier(7.945f, 19.818f, 10.460f, 22.835f, 13.000f, 21.798f);

    path.stroke();

    // Horizontal elliptical orbit
    path.move(21.798f, 11.000f);

    path.bezier(20.883f, 8.760f, 17.046f, 7.115f, 12.478f, 7.006f);

    path.bezier(7.910f, 6.896f, 3.776f, 8.350f, 2.438f, 10.537f);

    path.bezier(1.099f, 12.723f, 2.898f, 15.085f, 6.805f, 16.272f);

    path.bezier(10.713f, 17.460f, 15.734f, 17.171f, 19.000f, 15.571f);

    path.stroke();

    // Rotation arrowhead
    path.move(15.194f, 13.707f);
    path.line(19.008f, 15.567f);
    path.line(17.148f, 19.381f);
    path.stroke();
}

void draw_scale(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Outer resize boundary with rounded corners
    path.move(12, 3);
    path.line(5, 3);

    path.bezier(3.895f, 3.000f, 3.000f, 3.895f, 3.000f, 5.000f);

    path.line(3, 19);

    path.bezier(3.000f, 20.105f, 3.895f, 21.000f, 5.000f, 21.000f);

    path.line(19, 21);

    path.bezier(20.105f, 21.000f, 21.000f, 20.105f, 21.000f, 19.000f);

    path.line(21, 12);
    path.stroke();

    // Inner resize corner
    path.move(14, 15);
    path.line(9, 15);
    path.line(9, 10);
    path.stroke();

    // Upper-right expansion corner
    path.move(16, 3);
    path.line(21, 3);
    path.line(21, 8);
    path.stroke();

    // Diagonal resize direction
    path.move(21, 3);
    path.line(9, 15);
    path.stroke();
}

void draw_snap(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float s = size / 24.0f;

    const auto point = [&](float x, float y) -> ImVec2
    {
        return {position.x + x * s, position.y + y * s};
    };

    const ImU32 alpha = (color >> IM_COL32_A_SHIFT) & 0xFF;

    const ImU32 body_color = IM_COL32(215, 65, 75, alpha);
    const ImU32 pole_color = color;

    // Thick, curved horseshoe body
    draw_list->PathClear();
    draw_list->PathLineTo(point(6.0f, 7.0f));
    draw_list->PathLineTo(point(6.0f, 13.0f));

    draw_list->PathBezierCubicCurveTo(point(6.0f, 21.0f), point(18.0f, 21.0f), point(18.0f, 13.0f));

    draw_list->PathLineTo(point(18.0f, 7.0f));
    draw_list->PathStroke(body_color, 0, 6.0f * s);

    // Left metallic pole
    draw_list->AddRectFilled(point(3.0f, 3.0f), point(9.0f, 8.0f), pole_color, 0.8f * s);

    // Right metallic pole
    draw_list->AddRectFilled(point(15.0f, 3.0f), point(21.0f, 8.0f), pole_color, 0.8f * s);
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

void draw_directional_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Sun body
    draw_list->AddCircle(path.point(8, 8), 3.6f * path.scale, color, 24, path.thickness);

    // Upper ray
    path.move(8, 1.8f);
    path.line(8, 2.4f);
    path.stroke();

    // Left ray
    path.move(1.8f, 8);
    path.line(2.4f, 8);
    path.stroke();

    // Upper-left ray
    path.move(3.2f, 3.2f);
    path.line(4, 4);
    path.stroke();

    // Upper-right ray
    path.move(12, 4);
    path.line(12.8f, 3.2f);
    path.stroke();

    // Lower-left ray
    path.move(3.2f, 12.8f);
    path.line(4, 12);
    path.stroke();

    // Light direction
    path.move(12, 12);
    path.line(21, 21);
    path.stroke();

    // Arrowhead
    path.move(15, 21);
    path.line(21, 21);
    path.line(21, 15);
    path.stroke();
}

void draw_spot_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Light source
    draw_list->AddCircle(path.point(12, 4), 2.0f * path.scale, color, 16, path.thickness);

    // Cone silhouette
    path.move(10.5f, 6);
    path.line(4, 19);

    path.bezier(7, 22, 17, 22, 20, 19);

    path.line(13.5f, 6);
    path.stroke();

    // Back of the elliptical cone base
    path.move(4, 19);

    path.bezier(7, 16, 17, 16, 20, 19);

    path.stroke();
}

void draw_point_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    // Light source
    draw_list->AddCircle(path.point(12, 12), 4.0f * path.scale, color, 24, path.thickness);

    // Radial emission
    constexpr int ray_count = 8;
    constexpr float two_pi = 6.28318530718f;

    for (int i = 0; i < ray_count; ++i)
    {
        const float angle = two_pi * static_cast<float>(i) / static_cast<float>(ray_count);

        const float x = std::cos(angle);
        const float y = std::sin(angle);

        path.move(12.0f + x * 7.0f, 12.0f + y * 7.0f);

        path.line(12.0f + x * 10.0f, 12.0f + y * 10.0f);

        path.stroke();
    }
}

namespace
{

void draw_shadow_icon(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color, DrawIcon light_icon)
{
    // Draw the corresponding light icon
    light_icon(draw_list, position, size * 0.68f, color);

    IconPath path(draw_list, position, size, color);

    // Shared shadow indicator
    const ImVec2 center = path.point(19, 19);
    const float radius = 3.6f * path.scale;

    constexpr float half_pi = 1.57079632679f;

    // Filled half represents the shadowed region
    draw_list->PathClear();

    draw_list->PathArcTo(center, radius, -half_pi, half_pi, 16);

    draw_list->PathFillConvex(color);

    // Outer boundary
    draw_list->AddCircle(center, radius, color, 24, 1.5f * path.scale);
}

} // namespace

void draw_directional_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_shadow_icon(draw_list, position, size, color, draw_directional_light);
}

void draw_spot_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_shadow_icon(draw_list, position, size, color, draw_spot_light);
}

void draw_point_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    draw_shadow_icon(draw_list, position, size, color, draw_point_light);
}

void draw_shadow_caster(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    const ImU32 alpha = (color >> IM_COL32_A_SHIFT) & 0xFF;

    const ImU32 shadow_color = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * 0.40f) << IM_COL32_A_SHIFT);

    // Projected shadow
    // Draw first, so that the object appears in front of it
    draw_list->AddQuadFilled(path.point(7, 17), path.point(12, 14), path.point(22, 18), path.point(17, 21),
                             shadow_color);

    path.move(12, 14);
    path.line(22, 18);
    path.line(17, 21);
    path.line(7, 17);
    path.stroke();

    // Cube top face
    path.move(2, 5);
    path.line(7, 2);
    path.line(12, 5);
    path.line(7, 8);
    path.line(2, 5);
    path.stroke();

    // Left face
    path.move(2, 5);
    path.line(2, 14);
    path.line(7, 17);
    path.line(7, 8);
    path.stroke();

    // Right face
    path.move(12, 5);
    path.line(12, 14);
    path.line(7, 17);
    path.stroke();
}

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

void draw_shadow_map_generation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float scale = size / 24.0f;

    const auto point = [&](float x, float y)
    {
        return ImVec2(position.x + x * scale, position.y + y * scale);
    };

    // Preserve the caller's alpha for the projected shadow
    const ImU32 original_alpha = (color & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT;

    const ImU32 shadow_alpha = static_cast<ImU32>(float(original_alpha) * 0.45f);

    const ImU32 shadow_color = (color & ~IM_COL32_A_MASK) | (shadow_alpha << IM_COL32_A_SHIFT);

    // Projected shadow
    const ImVec2 shadow[] = {point(4.0f, 13.0f), point(14.0f, 13.0f), point(22.0f, 20.0f), point(12.0f, 20.0f)};

    draw_list->AddConvexPolyFilled(shadow, 4, shadow_color);

    // Shadow-casting object
    draw_list->AddRect(point(4.0f, 3.0f), point(14.0f, 13.0f), color, 1.0f * scale, ImDrawFlags_None, 1.6f * scale);

    // Ground plane
    draw_list->AddLine(point(2.0f, 20.0f), point(22.0f, 20.0f), color, 1.3f * scale);
}

void draw_volumetric_fog(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    const float scale = size / 24.0f;
    const float thickness = 1.6f * scale;

    const auto point = [&](float x, float y)
    {
        return ImVec2(position.x + x * scale, position.y + y * scale);
    };

    // Cloud outline
    draw_list->PathLineTo(point(4.0f, 10.0f));

    draw_list->PathBezierCubicCurveTo(point(0.5f, 10.0f), point(1.0f, 5.0f), point(5.0f, 5.0f));

    draw_list->PathBezierCubicCurveTo(point(5.0f, 0.0f), point(13.0f, 0.0f), point(14.0f, 5.0f));

    draw_list->PathBezierCubicCurveTo(point(20.0f, 2.0f), point(24.0f, 10.0f), point(19.0f, 10.0f));

    draw_list->PathStroke(color, ImDrawFlags_None, thickness);

    // Staggered fog layers
    constexpr float layers[][3] = {
        {3.0f, 15.0f, 13.0f}, {18.0f, 22.0f, 13.0f}, {2.0f, 7.0f, 17.0f}, {10.0f, 21.0f, 17.0f}, {5.0f, 18.0f, 21.0f}};

    for (const auto& layer : layers)
    {
        const ImVec2 start = point(layer[0], layer[2]);
        const ImVec2 end = point(layer[1], layer[2]);

        draw_list->AddLine(start, end, color, thickness);

        // Rounded endpoints
        draw_list->AddCircleFilled(start, thickness * 0.5f, color);

        draw_list->AddCircleFilled(end, thickness * 0.5f, color);
    }
}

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
