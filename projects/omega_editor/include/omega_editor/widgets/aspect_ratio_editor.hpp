#ifndef OMEGA_EDITOR_ASPECT_RATIO_EDITOR_HPP
#define OMEGA_EDITOR_ASPECT_RATIO_EDITOR_HPP

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace omega_editor::widgets
{

inline bool edit_aspect_ratio(const char* id, float& ratio)
{
    struct Preset
    {
        const char* label;
        float value;
    };

    constexpr Preset presets[] = {{"16:9", 16.0f / 9.0f}, {"16:10", 16.0f / 10.0f},
                                  {"4:3", 4.0f / 3.0f},   {"21:9", 21.0f / 9.0f},
                                  {"1:1", 1.0f},          {"9:16", 9.0f / 16.0f}};

    bool changed = false;

    ImGui::PushID(id);
    ImGui::BeginGroup();

    const float width = ImGui::GetContentRegionAvail().x;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;

    const bool horizontal = width >= ImGui::GetFontSize() * 9.0f;

    const float field_width = horizontal ? (width - spacing) * 0.5f : width;

    const char* preview = "Custom";

    for (const Preset& preset : presets)
    {
        if (std::abs(ratio - preset.value) < 0.0001f)
        {
            preview = preset.label;
            break;
        }
    }

    ImGui::SetNextItemWidth(field_width);

    if (ImGui::BeginCombo("##Preset", preview))
    {
        for (const Preset& preset : presets)
        {
            const bool selected = std::abs(ratio - preset.value) < 0.0001f;

            if (ImGui::Selectable(preset.label, selected) && !selected)
            {
                ratio = preset.value;
                changed = true;
            }

            if (selected)
                ImGui::SetItemDefaultFocus();
        }

        ImGui::EndCombo();
    }

    if (horizontal)
        ImGui::SameLine();

    ImGui::SetNextItemWidth(field_width);

    changed |= ImGui::DragFloat("##Ratio", &ratio, 0.01f, 0.01f, 10.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);

    ImGui::EndGroup();
    ImGui::PopID();

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASPECT_RATIO_EDITOR_HPP
