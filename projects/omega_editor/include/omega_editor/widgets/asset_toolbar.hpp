#ifndef OMEGA_EDITOR_ASSET_TOOLBAR_HPP
#define OMEGA_EDITOR_ASSET_TOOLBAR_HPP

#include <omega_editor/widgets/asset_icons.hpp>
#include <omega_editor/icons/icons.hpp>

#include <imgui.h>

namespace omega_editor::widgets
{

inline void asset_toolbar_same_line(float item_width, float spacing = -1.0f)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    if (spacing < 0.0f)
        spacing = style.ItemSpacing.x;

    const float right_edge = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;

    const float next_item_right = ImGui::GetItemRectMax().x + spacing + item_width;

    if (next_item_right <= right_edge)
        ImGui::SameLine(0.0f, spacing);
}

template <typename TCallback> void asset_info_button(TCallback&& render_info)
{
    const float button_size = ImGui::GetFrameHeight();
    const float icon_size = button_size * 0.72f;

    asset_toolbar_same_line(button_size);

    const bool clicked = ImGui::InvisibleButton("##AssetInfoButton", ImVec2(button_size, button_size));

    if (clicked)
        ImGui::OpenPopup("##AssetInfo");

    const bool hovered = ImGui::IsItemHovered();
    const bool opened = ImGui::IsPopupOpen("##AssetInfo");

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    const ImVec2 position{(min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f};

    const ImU32 color = ImGui::GetColorU32(opened    ? ImGuiCol_CheckMark
                                           : hovered ? ImGuiCol_Text
                                                     : ImGuiCol_TextDisabled);

    icons::draw_info(ImGui::GetWindowDrawList(), position, icon_size, color);

    ImGui::SetItemTooltip("Asset statistics and information");

    if (ImGui::BeginPopup("##AssetInfo"))
    {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetFontSize() * 22.0f);

        render_info();

        ImGui::PopTextWrapPos();

        ImGui::EndPopup();
    }
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_TOOLBAR_HPP
