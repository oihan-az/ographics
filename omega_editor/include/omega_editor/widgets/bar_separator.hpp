#ifndef OMEGA_EDITOR_BAR_SEPARATOR_HPP
#define OMEGA_EDITOR_BAR_SEPARATOR_HPP

#include <imgui.h>

#include <cmath>

namespace omega_editor::widgets
{

inline void bar_separator()
{
    constexpr float height = 16.0f;
    constexpr float width = 1.0f;
    constexpr float spacing = 8.0f;

    ImGui::SameLine(0.0f, spacing);

    const ImVec2 window_pos = ImGui::GetWindowPos();
    const ImVec2 window_size = ImGui::GetWindowSize();

    const float x = std::floor(ImGui::GetCursorScreenPos().x);

    const float y = std::floor(window_pos.y + (window_size.y - height) * 0.5f);

    // Reserve horizontal space without affecting vertical layout
    ImGui::Dummy(ImVec2(width, 0.0f));

    // Draw a pixel-aligned separator
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height),
                                              ImGui::GetColorU32(ImGuiCol_Separator));

    ImGui::SameLine(0.0f, spacing);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_BAR_SEPARATOR_HPP
