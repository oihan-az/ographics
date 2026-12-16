#ifndef OMEGA_EDITOR_SEGMENTED_CONTROL_HPP
#define OMEGA_EDITOR_SEGMENTED_CONTROL_HPP

#include <imgui.h>

#include <algorithm>
#include <cstddef>

namespace omega_editor::widgets
{

template <std::size_t label_count>
bool edit_segmented(const char* id, int& selected, const char* const (&labels)[label_count])
{
    static_assert(label_count > 0);

    bool changed = false;

    ImGui::PushID(id);
    ImGui::BeginGroup();

    const float width = ImGui::GetContentRegionAvail().x;

    constexpr float spacing = 1.0f;

    float largest_label = 0.0f;

    for (const char* label : labels)
    {
        largest_label = std::max(largest_label, ImGui::CalcTextSize(label).x);
    }

    const float minimum_button_width = largest_label + ImGui::GetStyle().FramePadding.x * 2.0f;

    const float required_width = minimum_button_width * float(label_count) + spacing * float(label_count - 1);

    if (width < required_width)
    {
        ImGui::SetNextItemWidth(width);

        changed = ImGui::Combo("##Selection", &selected, labels, static_cast<int>(label_count));
    }
    else
    {
        const float button_width = (width - spacing * float(label_count - 1)) / float(label_count);

        for (std::size_t i = 0; i < label_count; ++i)
        {
            if (i > 0)
                ImGui::SameLine(0.0f, spacing);

            ImGui::PushID(static_cast<int>(i));

            const bool active = selected == static_cast<int>(i);

            if (active)
            {
                const ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive);

                ImGui::PushStyleColor(ImGuiCol_Button, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
            }

            const bool pressed = ImGui::Button(labels[i], ImVec2(button_width, 0.0f));

            if (active)
                ImGui::PopStyleColor(3);

            if (pressed && !active)
            {
                selected = static_cast<int>(i);
                changed = true;
            }

            ImGui::PopID();
        }
    }

    ImGui::EndGroup();
    ImGui::PopID();

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_SEGMENTED_CONTROL_HPP
