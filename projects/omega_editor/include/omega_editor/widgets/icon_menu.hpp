#ifndef OMEGA_EDITOR_ICON_MENU_HPP
#define OMEGA_EDITOR_ICON_MENU_HPP

#include <omega_editor/icons/icons.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace omega_editor::widgets
{

namespace detail
{

// Reserve a font-scaled icon column while retaining ImGui's native menu behavior
inline std::string menu_icon_spacing()
{
    const float width = ImGui::GetTextLineHeight();
    const float space_width = ImGui::CalcTextSize(" ").x;
    const auto count = static_cast<size_t>(std::ceil(width / std::max(1.0f, space_width)));

    return std::string(count, ' ');
}

inline void draw_menu_icon(ImDrawList* draw, icons::DrawIcon icon, float x, float size, bool enabled)
{
    if (!ImGui::IsItemVisible())
        return;

    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    icon(draw, ImVec2(x, (min.y + max.y - size) * 0.5f), size,
         ImGui::GetColorU32(enabled ? ImGuiCol_Text : ImGuiCol_TextDisabled));
}

} // namespace detail

inline bool icon_menu_item(const char* label, icons::DrawIcon icon, bool enabled = true)
{
    const auto spacing = detail::menu_icon_spacing();
    auto* draw = ImGui::GetWindowDrawList();
    const auto cursor = ImGui::GetCursorScreenPos();
    const float size = ImGui::GetTextLineHeight();

    if (ImGui::GetCurrentWindowRead()->DC.LayoutType == ImGuiLayoutType_Horizontal)
    {
        const auto padded_label = spacing + " " + label;
        const float x = cursor.x + std::floor(ImGui::GetStyle().ItemSpacing.x * 0.5f);
        const bool clicked = ImGui::MenuItem(padded_label.c_str(), nullptr, false, enabled);
        detail::draw_menu_icon(draw, icon, x, size, enabled);
        return clicked;
    }

    const bool clicked = ImGui::MenuItemEx(label, spacing.c_str(), nullptr, false, enabled);
    detail::draw_menu_icon(draw, icon, cursor.x, size, enabled);

    return clicked;
}

inline bool begin_icon_menu(const char* label, icons::DrawIcon icon, bool enabled = true)
{
    auto* draw = ImGui::GetWindowDrawList();
    const auto cursor = ImGui::GetCursorScreenPos();
    const float size = ImGui::GetTextLineHeight();
    const auto spacing = detail::menu_icon_spacing();

    // Horizontal menu bars do not expose an icon column
    if (ImGui::GetCurrentWindowRead()->DC.LayoutType == ImGuiLayoutType_Horizontal)
    {
        const auto padded_label = spacing + " " + label;
        const float x = cursor.x + std::floor(ImGui::GetStyle().ItemSpacing.x * 0.5f);
        const bool open = ImGui::BeginMenu(padded_label.c_str(), enabled);
        detail::draw_menu_icon(draw, icon, x, size, enabled);
        return open;
    }

    const bool open = ImGui::BeginMenuEx(label, spacing.c_str(), enabled);
    detail::draw_menu_icon(draw, icon, cursor.x, size, enabled);

    return open;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ICON_MENU_HPP
