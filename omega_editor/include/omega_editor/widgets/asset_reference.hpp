#ifndef OMEGA_EDITOR_ASSET_REFERENCE_HPP
#define OMEGA_EDITOR_ASSET_REFERENCE_HPP

#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>

namespace omega_editor::widgets
{

struct AssetReferencePresentation
{
    std::string name;
    std::string detail;

    bool show_preview = false;

    std::optional<ImTextureID> preview;
    float preview_aspect = 1.0f;

    std::optional<ImVec4> preview_color;
};

template <typename THandle, typename TAcceptDrop, typename TNavigate>
bool edit_asset_reference(const char* label, THandle& handle, const AssetReferencePresentation& presentation,
                          TAcceptDrop&& accept_drop, TNavigate&& navigate, bool allow_clear = false)
{
    ImGui::PushID(label);

    const std::string_view visible_label = std::string_view(label).substr(0, std::string_view(label).find("##"));

    if (!visible_label.empty())
        ImGui::TextDisabled("%.*s", static_cast<int>(visible_label.size()), visible_label.data());

    constexpr float padding = 4.0f;

    const float height = presentation.show_preview ? 48.0f : 32.0f;

    const bool show_clear = allow_clear && handle.is_valid();

    const float clear_width = show_clear ? ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x : 0.0f;

    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x - clear_width);

    const bool clicked = ImGui::InvisibleButton("##Reference", ImVec2(width, height));

    const bool hovered = ImGui::IsItemHovered();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    ImDrawList& draw = *ImGui::GetWindowDrawList();

    draw.AddRectFilled(min, max, ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), 4.0f);

    draw.AddRect(min, max, ImGui::GetColorU32(ImGuiCol_Border), 4.0f);

    draw.PushClipRect(min, max, true);

    float text_x = min.x + padding;

    if (presentation.show_preview)
    {
        const ImVec2 preview_min(min.x + padding, min.y + padding);
        const ImVec2 preview_max(min.x + height - padding, max.y - padding);

        draw_asset_preview(draw, preview_min, preview_max, presentation.preview, presentation.preview_aspect,
                           presentation.preview_color);

        text_x = preview_max.x + 8.0f;
    }

    const float text_height = ImGui::GetTextLineHeight();

    const float content_height = presentation.detail.empty() ? text_height : text_height * 2.0f;

    const float text_y = min.y + (height - content_height) * 0.5f;

    // Asset name
    draw.AddText(Fonts::medium(), ImGui::GetFontSize(), ImVec2(text_x, text_y), ImGui::GetColorU32(ImGuiCol_Text),
                 presentation.name.c_str());

    // Asset detail
    if (!presentation.detail.empty())
    {
        draw.AddText(ImVec2(text_x, text_y + text_height), ImGui::GetColorU32(ImGuiCol_TextDisabled),
                     presentation.detail.c_str());
    }

    draw.PopClipRect();

    // The reference itself is the drop target
    const auto dropped = accept_drop();

    bool changed = false;

    if (dropped && handle != *dropped)
    {
        handle = *dropped;
        changed = true;
    }

    if (!dropped && clicked && handle.is_valid())
        navigate(handle);

    if (hovered)
        ImGui::SetTooltip("Click to inspect or drop a compatible asset here.");

    if (show_clear)
    {
        ImGui::SameLine();

        if (ImGui::Button("X", ImVec2(ImGui::GetFrameHeight(), height)))
        {
            handle = {};
            changed = true;
        }

        ImGui::SetItemTooltip("Clear reference");
    }

    ImGui::PopID();

    return changed;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_REFERENCE_HPP
