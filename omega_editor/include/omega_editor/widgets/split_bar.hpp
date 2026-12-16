#ifndef OMEGA_EDITOR_SPLIT_BAR_HPP
#define OMEGA_EDITOR_SPLIT_BAR_HPP

#include <imgui.h>

#include <algorithm>

namespace omega_editor::widgets
{

struct SplitBar
{
    bool hovered = false;
    bool first_hovered = false;
};

inline SplitBar draw_split_bar(const char* id, float fraction, float height, ImU32 first_color, ImU32 second_color)
{
    fraction = std::clamp(fraction, 0.0f, 1.0f);
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    const float split = origin.x + width * fraction;

    ImGui::InvisibleButton(id, ImVec2(width, height));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, end, second_color, 3.0f);
    if (fraction > 0.0f)
        draw->AddRectFilled(origin, ImVec2(split, end.y), first_color, 3.0f,
                            fraction >= 1.0f ? ImDrawFlags_RoundCornersAll : ImDrawFlags_RoundCornersLeft);

    draw->AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);

    const bool hovered = ImGui::IsItemHovered();
    return {hovered, hovered && ImGui::GetMousePos().x < split};
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_SPLIT_BAR_HPP
