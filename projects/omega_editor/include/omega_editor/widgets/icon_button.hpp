#ifndef OMEGA_EDITOR_ICON_BUTTON_HPP
#define OMEGA_EDITOR_ICON_BUTTON_HPP

#include <omega_editor/icons/icons.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor::widgets
{

inline bool icon_button(const char* id, icons::DrawIcon icon, const char* tooltip = nullptr, float button_size = 0.0f,
                        float icon_size = 16.0f)
{
    if (button_size <= 0.0f)
        button_size = ImGui::GetFrameHeight();

    icon_size = std::min(icon_size, button_size);

    const bool pressed = ImGui::Button(id, ImVec2(button_size, button_size));

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const ImVec2 position{min.x + (max.x - min.x - icon_size) * 0.5f, min.y + (max.y - min.y - icon_size) * 0.5f};

        icon(ImGui::GetWindowDrawList(), position, icon_size, ImGui::GetColorU32(ImGuiCol_Text));
    }

    if (tooltip && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_AllowWhenDisabled))
    {
        ImGui::SetTooltip("%s", tooltip);
    }

    return pressed;
}

inline bool icon_text_button(const char* label, icons::DrawIcon icon, const ImVec2& size, float icon_size = 18.0f)
{
    ImGui::PushID(label);
    const bool pressed = ImGui::Button("##IconTextButton", size);

    if (ImGui::IsItemVisible())
    {
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        const auto text_size = ImGui::CalcTextSize(label);
        const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
        const float x = (min.x + max.x - icon_size - spacing - text_size.x) * 0.5f;
        const float y = (min.y + max.y) * 0.5f;
        const ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
        auto* draw = ImGui::GetWindowDrawList();

        draw->PushClipRect(min, max, true);
        icon(draw, ImVec2(x, y - icon_size * 0.5f), icon_size, color);
        draw->AddText(ImVec2(x + icon_size + spacing, y - text_size.y * 0.5f), color, label);
        draw->PopClipRect();
    }

    ImGui::PopID();

    return pressed;
}

inline bool reset_button(const char* id, const char* tooltip = "Restore defaults")
{
    return icon_button(id, icons::draw_reset, tooltip);
}

inline bool reset_button_right(const char* id, const char* tooltip = "Restore defaults")
{
    ImGui::SameLine();

    const float button_size = ImGui::GetFrameHeight();

    const float position = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - button_size;

    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), position));

    return reset_button(id, tooltip);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ICON_BUTTON_HPP
