#ifndef OMEGA_EDITOR_ANGLE_EDITOR_HPP
#define OMEGA_EDITOR_ANGLE_EDITOR_HPP

#include <omega_editor/ui/visualization_colors.hpp>
#include <omega_editor/widgets/range_editor.hpp>

#include <imgui.h>

#include <algorithm>
#include <numbers>

namespace omega_editor::widgets
{

inline constexpr float radians_per_degree = std::numbers::pi_v<float> / 180.0f;

inline void draw_angle_preview(float outer_degrees, float inner_degrees = -1.0f)
{
    const float width = ImGui::GetContentRegionAvail().x;

    if (width < 55.0f)
        return;

    const float height = std::min(90.0f, width * 0.55f);

    ImGui::Dummy(ImVec2(width, height));

    if (!ImGui::IsItemVisible())
        return;

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    ImDrawList* draw = ImGui::GetWindowDrawList();

    draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);

    const ImVec2 origin{(min.x + max.x) * 0.5f, min.y + 8.0f};

    const float radius = std::min(width * 0.45f, height - 16.0f);

    constexpr float direction = std::numbers::pi_v<float> * 0.5f;

    const auto draw_sector = [&](float degrees, const ImVec4& color, float opacity)
    {
        if (degrees <= 0.0f)
            return;

        const float half_angle = std::clamp(degrees, 0.0f, 179.0f) * radians_per_degree * 0.5f;

        const float start = direction - half_angle;
        const float end = direction + half_angle;

        // Filled angular sector
        draw->PathLineTo(origin);

        draw->PathArcTo(origin, radius, start, end, 32);

        draw->PathFillConvex(visualization_colors::u32(color, opacity));

        // Sector outline
        draw->PathLineTo(origin);

        draw->PathArcTo(origin, radius, start, end, 32);

        draw->PathStroke(visualization_colors::u32(color), ImDrawFlags_Closed, 1.5f);
    };

    draw->PushClipRect(min, max, true);

    // Central direction
    draw->AddLine(origin, ImVec2(origin.x, origin.y + radius),
                  visualization_colors::u32(visualization_colors::neutral, 0.4f));

    draw_sector(outer_degrees, visualization_colors::blue, 0.15f);

    if (inner_degrees >= 0.0f)
    {
        draw_sector(inner_degrees, visualization_colors::teal, 0.30f);
    }

    draw->AddCircleFilled(origin, 3.0f, ImGui::GetColorU32(ImGuiCol_Text));

    draw->PopClipRect();
}

inline bool edit_angle(const char* id, float& radians, float minimum_degrees, float maximum_degrees)
{
    return ImGui::SliderAngle(id, &radians, minimum_degrees, maximum_degrees, "%.1f deg", ImGuiSliderFlags_AlwaysClamp);
}

inline bool edit_field_of_view(const char* id, float& radians)
{
    ImGui::BeginGroup();

    const bool changed = edit_angle(id, radians, 1.0f, 179.0f);

    draw_angle_preview(radians / radians_per_degree);

    ImGui::EndGroup();

    return changed;
}

inline bool edit_spot_cone(const char* id, float& inner_radians, float& outer_radians)
{
    float inner = inner_radians / radians_per_degree;

    float outer = outer_radians / radians_per_degree;

    RangeEditorOptions options{};

    options.minimum = 0.0f;
    options.maximum = 179.0f;
    options.minimum_gap = 0.1f;

    options.first_speed = 0.5f;
    options.second_speed = 0.5f;

    options.first_label = "Inner";
    options.second_label = "Outer";

    options.first_format = "%.1f deg";
    options.second_format = "%.1f deg";

    options.show_track = true;

    ImGui::BeginGroup();

    const bool changed = edit_range(id, inner, outer, options);

    draw_angle_preview(outer, inner);

    ImGui::EndGroup();

    if (changed)
    {
        inner_radians = inner * radians_per_degree;
        outer_radians = outer * radians_per_degree;
    }

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ANGLE_EDITOR_HPP
