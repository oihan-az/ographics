#ifndef OMEGA_EDITOR_RANGE_EDITOR_HPP
#define OMEGA_EDITOR_RANGE_EDITOR_HPP

#include <omega_editor/widgets/scalar_editor.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace omega_editor::widgets
{

struct RangeEditorOptions
{
    float minimum = -maximum_float;
    float maximum = maximum_float;

    // Optional independent upper bound for the first value
    float first_maximum = maximum_float;

    float minimum_gap = 0.0f;

    float first_speed = 0.1f;
    float second_speed = 0.1f;

    const char* first_label = "Minimum";
    const char* second_label = "Maximum";

    const char* first_format = "%.3f";
    const char* second_format = "%.3f";

    bool show_track = false;
};

inline bool edit_range(const char* id, float& first, float& second, const RangeEditorOptions& options = {})
{
    const float gap = std::max(0.0f, options.minimum_gap);

    // nextafter also preserves strict ordering when a small gap
    // becomes smaller than the floating-point precision
    const auto below = [&](float value)
    {
        if (gap == 0.0f)
            return value;

        return std::min(value - gap, std::nextafter(value, -std::numeric_limits<float>::infinity()));
    };

    const auto above = [&](float value)
    {
        if (gap == 0.0f)
            return value;

        return std::max(value + gap, std::nextafter(value, std::numeric_limits<float>::infinity()));
    };

    const float first_limit = std::min(options.first_maximum, below(options.maximum));

    if (first_limit < options.minimum || above(options.minimum) > options.maximum)
    {
        return false;
    }

    float lower = std::clamp(std::isfinite(first) ? first : options.minimum, options.minimum, first_limit);

    float upper = std::clamp(std::isfinite(second) ? second : options.maximum, above(lower), options.maximum);

    ImGui::PushID(id);
    ImGui::BeginGroup();

    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);

    const float frame_height = ImGui::GetFrameHeight();

    // Interactive dual-handle range track
    const double domain = double(options.maximum) - double(options.minimum);

    if (options.show_track && width > 24.0f && domain > 0.0 && std::isfinite(domain))
    {
        ImGui::InvisibleButton("##RangeTrack", ImVec2(width, frame_height));

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        constexpr float radius = 5.0f;

        const float left = min.x + radius + 2.0f;
        const float right = max.x - radius - 2.0f;
        const float center_y = (min.y + max.y) * 0.5f;

        const auto position = [&](float value)
        {
            const float fraction = static_cast<float>((double(value) - options.minimum) / domain);

            return std::lerp(left, right, fraction);
        };

        ImGuiStorage* storage = ImGui::GetStateStorage();

        const ImGuiID handle_id = ImGui::GetID("ActiveRangeHandle");

        if (ImGui::IsItemActivated() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            const float mouse_x = ImGui::GetIO().MousePos.x;

            const float lower_distance = std::abs(mouse_x - position(lower));

            const float upper_distance = std::abs(mouse_x - position(upper));

            int handle = lower_distance < upper_distance ? 0 : 1;

            if (lower == upper)
                handle = mouse_x < position(lower) ? 0 : 1;

            storage->SetInt(handle_id, handle);
        }

        if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            const float fraction = std::clamp((ImGui::GetIO().MousePos.x - left) / (right - left), 0.0f, 1.0f);

            const float value = static_cast<float>(double(options.minimum) + double(fraction) * domain);

            if (storage->GetInt(handle_id, 0) == 0)
            {
                lower = std::clamp(value, options.minimum, std::min(first_limit, below(upper)));
            }
            else
            {
                upper = std::clamp(value, above(lower), options.maximum);
            }
        }

        if (ImGui::IsItemVisible())
        {
            ImDrawList* draw = ImGui::GetWindowDrawList();

            const float x0 = position(lower);
            const float x1 = position(upper);

            draw->AddRectFilled(ImVec2(left, center_y - 2.0f), ImVec2(right, center_y + 2.0f),
                                ImGui::GetColorU32(ImGuiCol_FrameBg), 2.0f);

            draw->AddRectFilled(ImVec2(x0, center_y - 2.0f), ImVec2(x1, center_y + 2.0f),
                                ImGui::GetColorU32(ImGuiCol_SliderGrabActive), 2.0f);

            const ImU32 handle_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);

            draw->AddCircleFilled(ImVec2(x0, center_y), radius, handle_color);

            draw->AddCircleFilled(ImVec2(x1, center_y), radius, handle_color);
        }
    }

    // Precise numeric editing
    const float spacing = ImGui::GetStyle().ItemSpacing.x;

    const float minimum_field_width =
        std::max(ImGui::GetFontSize() * 6.0f,
                 std::max(ImGui::CalcTextSize(options.first_label).x, ImGui::CalcTextSize(options.second_label).x));

    const bool horizontal = width >= minimum_field_width * 2.0f + spacing;

    const float field_width = horizontal ? (width - spacing) * 0.5f : width;

    ImGui::BeginGroup();

    ImGui::TextDisabled("%s", options.first_label);

    ImGui::SetNextItemWidth(field_width);

    float candidate = lower;

    if (ImGui::DragFloat("##First", &candidate, options.first_speed, options.minimum,
                         std::min(first_limit, below(upper)), options.first_format, ImGuiSliderFlags_AlwaysClamp) &&
        std::isfinite(candidate))
    {
        lower = std::clamp(candidate, options.minimum, std::min(first_limit, below(upper)));
    }

    ImGui::EndGroup();

    if (horizontal)
        ImGui::SameLine(0.0f, spacing);

    ImGui::BeginGroup();

    ImGui::TextDisabled("%s", options.second_label);

    ImGui::SetNextItemWidth(field_width);

    candidate = upper;

    if (ImGui::DragFloat("##Second", &candidate, options.second_speed, above(lower), options.maximum,
                         options.second_format, ImGuiSliderFlags_AlwaysClamp) &&
        std::isfinite(candidate))
    {
        upper = std::clamp(candidate, above(lower), options.maximum);
    }

    ImGui::EndGroup();

    ImGui::EndGroup();
    ImGui::PopID();

    const bool changed = first != lower || second != upper;

    first = lower;
    second = upper;

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_RANGE_EDITOR_HPP
