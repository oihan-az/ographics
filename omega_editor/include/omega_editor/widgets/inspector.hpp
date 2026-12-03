#ifndef OMEGA_EDITOR_INSPECTOR_HPP
#define OMEGA_EDITOR_INSPECTOR_HPP

#include <imgui.h>

#include <algorithm>

namespace omega_editor::widgets
{

inline constexpr ImGuiTreeNodeFlags section_flags = ImGuiTreeNodeFlags_SpanAvailWidth;
inline const ImVec4 status_valid_color(0.45f, 0.75f, 0.55f, 1.0f);
inline const ImVec4 status_pending_color(0.90f, 0.65f, 0.35f, 1.0f);

inline bool begin_properties(const char* id)
{
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float label_width = std::min(ImGui::GetFontSize() * 10.0f, available_width * 0.45f);
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings;

    if (!ImGui::BeginTable(id, 2, flags))
        return false;

    ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, label_width);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
    return true;
}

inline void property(const char* label)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::TableSetColumnIndex(1);
    ImGui::SetNextItemWidth(-1.0f);
}

inline bool begin_overview(const char* id, int columns = 2)
{
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings;
    if (!ImGui::BeginTable(id, columns, flags))
        return false;

    ImGui::TableNextRow();
    return true;
}

inline void overview_column(int column, const char* label)
{
    ImGui::TableSetColumnIndex(column);
    ImGui::TextDisabled("%s", label);
}

} // namespace omega_editor::widgets

#endif