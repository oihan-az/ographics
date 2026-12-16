#ifndef OMEGA_EDITOR_SCALAR_EDITOR_HPP
#define OMEGA_EDITOR_SCALAR_EDITOR_HPP

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace omega_editor::widgets
{

inline constexpr float maximum_float = std::numeric_limits<float>::max();

// Normalized percentage stored internally as a fraction
inline bool edit_percentage(const char* id, float& value, float minimum = 0.0f, float maximum = 1.0f)
{
    float percentage = value * 100.0f;

    if (!ImGui::SliderFloat(id, &percentage, minimum * 100.0f, maximum * 100.0f, "%.1f%%",
                            ImGuiSliderFlags_AlwaysClamp))
    {
        return false;
    }

    if (!std::isfinite(percentage))
        return false;

    const float updated = std::clamp(percentage / 100.0f, minimum, maximum);

    if (updated == value)
        return false;

    value = updated;

    return true;
}

// Non-negative quantity without an artificial practical upper limit
inline bool edit_positive(const char* id, float& value, float speed = 0.1f, float minimum = 0.0f,
                          const char* format = "%.3f")
{
    float updated = value;

    if (!ImGui::DragFloat(id, &updated, speed, minimum, maximum_float, format, ImGuiSliderFlags_AlwaysClamp))
    {
        return false;
    }

    if (!std::isfinite(updated))
        return false;

    updated = std::max(minimum, updated);

    if (updated == value)
        return false;

    value = updated;

    return true;
}

// Bounded value spanning several orders of magnitude
inline bool edit_log_float(const char* id, float& value, float minimum, float maximum, const char* format = "%.4f")
{
    float updated = value;

    if (!ImGui::SliderFloat(id, &updated, minimum, maximum, format,
                            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp))
    {
        return false;
    }

    if (!std::isfinite(updated))
        return false;

    updated = std::clamp(updated, minimum, maximum);

    if (updated == value)
        return false;

    value = updated;

    return true;
}

// Edit a value using different display units
// Bounds are expressed in the original storage units
// Speed is expressed in the display units
inline bool edit_scaled_float(const char* id, float& value, float display_scale, float speed, float minimum,
                              float maximum, const char* format)
{
    if (!std::isfinite(display_scale) || display_scale <= 0.0f || minimum > maximum)
    {
        return false;
    }

    const auto to_display = [display_scale](float v)
    {
        return static_cast<float>(
            std::clamp(double(v) * double(display_scale), -double(maximum_float), double(maximum_float)));
    };

    float displayed = to_display(value);

    if (!ImGui::DragFloat(id, &displayed, speed, to_display(minimum), to_display(maximum), format,
                          ImGuiSliderFlags_AlwaysClamp))
    {
        return false;
    }

    if (!std::isfinite(displayed))
        return false;

    const float updated =
        static_cast<float>(std::clamp(double(displayed) / double(display_scale), double(minimum), double(maximum)));

    if (updated == value)
        return false;

    value = updated;

    return true;
}

// Bounded factor with descriptive endpoints
inline bool edit_factor(const char* id, float& value, float minimum, float maximum, const char* left_label,
                        const char* right_label, const char* format = "%.2f")
{
    const float width = ImGui::GetContentRegionAvail().x;
    const float start = ImGui::GetCursorPosX();

    ImGui::BeginGroup();

    ImGui::SetNextItemWidth(width);

    const bool changed = ImGui::SliderFloat(id, &value, minimum, maximum, format, ImGuiSliderFlags_AlwaysClamp);

    const float left_width = ImGui::CalcTextSize(left_label).x;

    const float right_width = ImGui::CalcTextSize(right_label).x;

    if (width >= left_width + right_width + ImGui::GetStyle().ItemSpacing.x)
    {
        ImGui::TextDisabled("%s", left_label);

        ImGui::SameLine();

        ImGui::SetCursorPosX(start + width - right_width);

        ImGui::TextDisabled("%s", right_label);
    }

    ImGui::EndGroup();

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_SCALAR_EDITOR_HPP
