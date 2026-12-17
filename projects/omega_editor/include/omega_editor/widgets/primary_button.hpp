#ifndef OMEGA_EDITOR_PRIMARY_BUTTON_HPP
#define OMEGA_EDITOR_PRIMARY_BUTTON_HPP

#include <imgui.h>

namespace omega_editor::widgets
{

inline bool primary_button(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f))
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));

    const bool clicked = ImGui::Button(label, size);

    ImGui::PopStyleColor(2);
    return clicked;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_PRIMARY_BUTTON_HPP
