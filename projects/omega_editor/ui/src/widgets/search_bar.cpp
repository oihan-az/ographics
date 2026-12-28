#include <omega_editor/icons/icons.hpp>
#include <omega_editor/icons/icon_path.hpp>
#include <omega_editor/widgets/search_bar.hpp>

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>

namespace omega_editor::icons
{

namespace
{

void draw_search(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color)
{
    IconPath path(draw_list, position, size, color);

    draw_list->AddCircle(path.point(10.5f, 10.5f), 6.5f * path.scale, color, 24, path.thickness);

    path.move(15.2f, 15.2f);
    path.line(21.0f, 21.0f);
    path.stroke();
}

} // namespace

} // namespace omega_editor::icons

namespace omega_editor::widgets
{

bool search_bar(const char* id, const char* hint, std::string& query, float width)
{
    ImGui::PushID(id);

    const ImGuiStyle& style = ImGui::GetStyle();

    const float height = ImGui::GetFrameHeight();
    const float icon_size = height * 0.60f;

    const float content_width = ImGui::GetContentRegionAvail().x;

    const float available_width = width > 0.0f ? std::min(width, content_width) : content_width;

    const float input_width = std::max(1.0f, available_width - icon_size - height - style.ItemSpacing.x * 2.0f);

    // Search icon
    ImGui::Dummy(ImVec2(icon_size, height));

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const ImVec2 position(min.x, (min.y + max.y - icon_size) * 0.5f);

        icons::draw_search(ImGui::GetWindowDrawList(), position, icon_size, ImGui::GetColorU32(ImGuiCol_TextDisabled));
    }

    ImGui::SameLine();

    // Search input
    ImGui::SetNextItemWidth(input_width);

    bool changed = ImGui::InputTextWithHint("##Query", hint, &query);

    ImGui::SameLine();

    // Clear search button
    ImGui::BeginDisabled(query.empty());

    if (ImGui::Button("##Clear", ImVec2(height, height)))
    {
        query.clear();

        changed = true;
    }

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const ImVec2 position((min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f);

        icons::draw_close(ImGui::GetWindowDrawList(), position, icon_size, ImGui::GetColorU32(ImGuiCol_Text));
    }

    ImGui::SetItemTooltip("Clear search");

    ImGui::EndDisabled();

    ImGui::PopID();

    return changed;
}

} // namespace omega_editor::widgets
