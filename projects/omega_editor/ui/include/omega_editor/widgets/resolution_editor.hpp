#ifndef OMEGA_EDITOR_RESOLUTION_EDITOR_HPP
#define OMEGA_EDITOR_RESOLUTION_EDITOR_HPP

#include <imgui.h>

#include <cstdint>
#include <string>

namespace omega_editor::widgets
{

inline bool edit_resolution(const char* id, uint32_t& value, uint32_t minimum, uint32_t maximum, bool square = true)
{
    if (minimum == 0 || maximum < minimum)
        return false;

    const auto format = [square](uint32_t resolution)
    {
        std::string label = std::to_string(resolution);

        if (square)
        {
            label += " x ";
            label += std::to_string(resolution);
        }

        return label;
    };

    bool changed = false;

    const std::string preview = format(value);

    if (ImGui::BeginCombo(id, preview.c_str()))
    {
        for (uint32_t resolution = minimum; resolution <= maximum;)
        {
            const bool selected = resolution == value;

            const std::string label = format(resolution);

            if (ImGui::Selectable(label.c_str(), selected) && !selected)
            {
                value = resolution;
                changed = true;
            }

            if (selected)
                ImGui::SetItemDefaultFocus();

            if (resolution > maximum / 2u)
                break;

            resolution *= 2u;
        }

        ImGui::EndCombo();
    }

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_RESOLUTION_EDITOR_HPP
