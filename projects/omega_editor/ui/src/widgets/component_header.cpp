#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor::widgets
{

ComponentHeaderResult component_header(const char* label, icons::DrawIcon icon, bool force_open, bool removable,
                                       bool* enabled, bool resettable)
{
    const fonts::ScopedFont font(fonts::semibold());

    ImGui::PushID(label);

    ComponentHeaderResult result{};

    const ImGuiStyle& style = ImGui::GetStyle();

    // Persistent expansion state
    ImGuiStorage* storage = ImGui::GetStateStorage();

    const ImGuiID open_id = ImGui::GetID("##OpenState");

    result.opened = storage->GetBool(open_id, false);

    // External navigation can force the section open
    if (force_open)
    {
        result.opened = true;
        storage->SetBool(open_id, true);
    }

    // Use the generic component icon when none is specified
    if (!icon)
        icon = icons::draw_default_component;

    // Layout
    const float available_width = ImGui::GetContentRegionAvail().x;

    if (available_width < 4.0f)
    {
        ImGui::PopID();
        return result;
    }

    const float height = ImGui::GetFrameHeight() + 4.0f;
    const float remove_width = removable ? std::min(height, available_width * 0.3f) : 0.0f;
    const float spacing = removable ? std::min(style.ItemInnerSpacing.x, available_width * 0.1f) : 0.0f;
    // Reserve a separate hit target. The title clips before the checkbox
    const float remaining = available_width - remove_width - spacing;
    const float action_width = height + style.ItemInnerSpacing.x;
    const bool show_toggle = enabled && remaining >= action_width + 1.0f;
    const float after_toggle = remaining - (show_toggle ? action_width : 0.0f);
    const bool show_reset = resettable && after_toggle >= action_width + 1.0f;
    const float header_width = after_toggle - (show_reset ? action_width : 0.0f);

    const float icon_size = ImGui::GetFontSize() + 2.0f;
    const float disclosure_size = ImGui::GetFontSize();
    const float padding = style.FramePadding.x;

    // =========================================================
    // Component header
    // =========================================================
    if (ImGui::Button("##Header", ImVec2(header_width, height)))
    {
        result.opened = !result.opened;

        storage->SetBool(open_id, result.opened);
    }

    // Draw custom header content over the button
    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const float center_y = (min.y + max.y) * 0.5f;

        float x = min.x + padding;

        const ImU32 secondary_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

        const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_Text);

        draw_list->PushClipRect(min, max, true);

        // Disclosure arrow
        icons::draw_disclosure(draw_list, ImVec2(x, center_y - disclosure_size * 0.5f), disclosure_size, result.opened,
                               secondary_color);

        x += disclosure_size + style.ItemInnerSpacing.x;

        // Component icon
        icon(draw_list, ImVec2(x, center_y - icon_size * 0.5f), icon_size, secondary_color);

        x += icon_size + style.ItemInnerSpacing.x;

        // Component name
        draw_list->AddText(ImVec2(x, center_y - ImGui::GetTextLineHeight() * 0.5f), text_color, label);

        draw_list->PopClipRect();
    }

    if (show_reset)
    {
        ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
        result.reset_requested =
            icon_button("##ResetFeature", icons::draw_reset, nullptr, height, ImGui::GetFontSize());
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("Reset %s to defaults", label);
    }

    if (show_toggle)
    {
        ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
        // Match the taller header button without changing the layout of other rows
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, style.FramePadding.y + 2.0f));
        ImGui::Checkbox("##Enabled", enabled);
        ImGui::PopStyleVar();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("%s %s", *enabled ? "Disable" : "Enable", label);
    }

    if (!removable)
    {
        ImGui::PopID();
        return result;
    }

    // =========================================================
    // Remove button
    // =========================================================
    ImGui::SameLine(0.0f, spacing);

    result.remove_requested = ImGui::Button("##Remove", ImVec2(remove_width, height));

    const bool remove_hovered = ImGui::IsItemHovered();
    const bool remove_active = ImGui::IsItemActive();

    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);

        const float close_size = std::min(disclosure_size, remove_width);

        const ImU32 color =
            ImGui::GetColorU32(remove_hovered || remove_active ? ImVec4(0.85f, 0.35f, 0.35f, 1.0f)
                                                               : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

        draw_list->PushClipRect(min, max, true);

        icons::draw_close(draw_list, ImVec2(center.x - close_size * 0.5f, center.y - close_size * 0.5f), close_size,
                          color);

        draw_list->PopClipRect();
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
    {
        ImGui::SetTooltip("Remove %s", label);
    }

    ImGui::PopID();

    return result;
}

} // namespace omega_editor::widgets
