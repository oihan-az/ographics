#ifndef OMEGA_EDITOR_WIDGETS_UNSAVED_STATUS_HPP
#define OMEGA_EDITOR_WIDGETS_UNSAVED_STATUS_HPP

#include <imgui.h>

namespace omega_editor::widgets
{
inline float unsaved_status_width()
{
    return ImGui::GetTextLineHeight() * 0.65f + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize("Unsaved").x;
}

inline void unsaved_status(float height, const char* tooltip)
{
    const float dot_size = ImGui::GetTextLineHeight();
    const float dot_width = dot_size * 0.65f;
    const auto color = ImGui::GetColorU32(ImVec4(0.95f, 0.67f, 0.25f, 1.0f));
    const auto text_size = ImGui::CalcTextSize("Unsaved");
    ImGui::Dummy(ImVec2(unsaved_status_width(), height));
    if (ImGui::IsItemVisible())
    {
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        const float y = (min.y + max.y) * 0.5f;
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddCircleFilled(ImVec2(min.x + dot_width * 0.5f, y), dot_size * 0.20f, color);
        draw->AddText(ImVec2(min.x + dot_width + ImGui::GetStyle().ItemInnerSpacing.x, y - text_size.y * 0.5f), color,
                      "Unsaved");
    }
    ImGui::SetItemTooltip("%s", tooltip);
}
} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_WIDGETS_UNSAVED_STATUS_HPP
