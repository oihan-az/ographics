#include <omega_editor/layout/window_icons.hpp>

namespace omega_editor::icons
{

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

} // namespace omega_editor::icons
