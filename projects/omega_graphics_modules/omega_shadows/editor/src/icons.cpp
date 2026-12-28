#include <omega_shadows_editor/icons.hpp>
#include <omega_lights_editor/icons.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>

namespace omega_editor::icons
{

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

} // namespace omega_editor::icons
