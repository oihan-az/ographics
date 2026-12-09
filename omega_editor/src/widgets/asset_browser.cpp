#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>

#include <algorithm>

namespace
{

using namespace omega_editor::widgets;

void push_asset_id(const AssetBrowserKey& key)
{
    ImGui::PushID(key.type.name());
    ImGui::PushID(static_cast<int>(key.index));
    ImGui::PushID(static_cast<int>(key.generation));
}

void pop_asset_id()
{
    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

void draw_preview(const AssetBrowserItem& item, const ImVec2& min, const ImVec2& max,
                  const AssetPreviewProvider& provider)
{
    ImDrawList& draw = *ImGui::GetWindowDrawList();

    std::optional<ImTextureID> texture;

    if (provider)
        texture = provider(item.preview_texture.value_or(item.key));

    // Regular image preview or rendered material thumbnail
    if (!item.preview_color || (texture && !item.preview_texture))
    {
        draw_asset_thumbnail(draw, min, max, texture, item.preview_aspect);

        return;
    }

    // Circular material preview
    draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);

    const ImVec2 center{(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f};

    const float radius = std::min(max.x - min.x, max.y - min.y) * 0.38f;

    const ImU32 tint = ImGui::GetColorU32(*item.preview_color);

    if (texture)
    {
        const ImVec2 image_min(center.x - radius, center.y - radius);
        const ImVec2 image_max(center.x + radius, center.y + radius);

        draw.AddImageRounded(*texture, image_min, image_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint, radius,
                             ImDrawFlags_RoundCornersAll);
    }
    else
    {
        draw.AddCircleFilled(center, radius, tint);
    }

    draw.AddCircle(center, radius, ImGui::GetColorU32(ImGuiCol_Border));
}

void render_asset_tooltip(const AssetBrowserItem& item, std::initializer_list<const char*> columns)
{
    ImGui::BeginTooltip();

    ImGui::TextUnformatted(item.name.c_str());
    ImGui::Separator();

    ImGui::Text("Index: %u", item.key.index);
    ImGui::Text("Generation: %u", item.key.generation);

    size_t index = 0;

    for (const char* column : columns)
    {
        if (index >= item.cells.size())
            break;

        const auto& cell = item.cells[index++];

        ImGui::Text("%s: %s", column, cell.text.c_str());
    }

    ImGui::EndTooltip();
}

} // namespace

namespace omega_editor::widgets
{

void AssetBrowser::render_toolbar()
{
    if (ImGui::RadioButton("List", m_view_mode == ViewMode::List))
        m_view_mode = ViewMode::List;

    ImGui::SameLine();

    if (ImGui::RadioButton("Grid", m_view_mode == ViewMode::Grid))
        m_view_mode = ViewMode::Grid;

    if (m_view_mode == ViewMode::Grid)
    {
        ImGui::SameLine();

        ImGui::SetNextItemWidth(120.0f);

        ImGui::SliderInt("Columns", &m_grid_columns, min_columns, max_columns, "%d", ImGuiSliderFlags_AlwaysClamp);

        ImGui::SetItemTooltip("Number of assets per row");
    }
}

void AssetBrowser::select(const AssetBrowserKey& key)
{
    m_selected = key;
}

const std::optional<AssetBrowserKey>& AssetBrowser::selected() const
{
    return m_selected;
}

void AssetBrowser::clear_selection()
{
    m_selected.reset();
}

void AssetBrowser::render(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                          const AssetPreviewProvider& preview, const AssetDragSource& drag_source)
{
    if (m_selected)
    {
        const bool exists = std::any_of(items.begin(), items.end(),
                                        [this](const AssetBrowserItem& item) { return item.key == *m_selected; });

        if (!exists)
            m_selected.reset();
    }

    ImGui::PushID(this);

    switch (m_view_mode)
    {
    case ViewMode::List:
        render_list(items, columns, preview, drag_source);
        break;

    case ViewMode::Grid:
        render_grid(items, columns, preview, drag_source);
        break;
    }

    ImGui::PopID();
}

void AssetBrowser::render_list(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                               const AssetPreviewProvider& preview, const AssetDragSource& drag_source)
{
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                      ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                      ImGuiTableFlags_SizingStretchProp;

    const int column_count = static_cast<int>(columns.size()) + 1;

    if (!ImGui::BeginTable("AssetList", column_count, flags))
        return;

    ImGui::TableSetupColumn("Asset", ImGuiTableColumnFlags_WidthStretch, 1.5f);

    for (const char* column : columns)
    {
        ImGui::TableSetupColumn(column, ImGuiTableColumnFlags_WidthStretch);
    }

    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    constexpr float preview_size = 32.0f;

    for (const AssetBrowserItem& item : items)
    {
        if (!item.visible)
            continue;

        push_asset_id(item.key);

        ImGui::TableNextRow();

        if (ImGui::TableSetColumnIndex(0))
        {
            const ImVec2 min = ImGui::GetCursorScreenPos();
            const ImVec2 max(min.x + preview_size, min.y + preview_size);

            if (ImGui::IsRectVisible(min, max))
                draw_preview(item, min, max, preview);

            ImGui::Dummy(ImVec2(preview_size, preview_size));
            ImGui::SameLine();

            const bool selected = m_selected && *m_selected == item.key;

            if (ImGui::Selectable(item.name.c_str(), selected, ImGuiSelectableFlags_None, ImVec2(0.0f, preview_size)))
            {
                m_selected = item.key;
            }

            if (drag_source)
                drag_source(item.key);

            if (ImGui::IsItemHovered())
                render_asset_tooltip(item, columns);
        }

        for (int i = 0; i < column_count - 1; ++i)
        {
            if (!ImGui::TableSetColumnIndex(i + 1))
                continue;

            if (static_cast<size_t>(i) >= item.cells.size())
                continue;

            const auto& cell = item.cells[i];

            if (cell.color)
                ImGui::TextColored(*cell.color, "%s", cell.text.c_str());
            else
                ImGui::TextUnformatted(cell.text.c_str());
        }

        pop_asset_id();
    }

    ImGui::EndTable();
}

void AssetBrowser::render_grid(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                               const AssetPreviewProvider& preview, const AssetDragSource& drag_source)
{
    if (!ImGui::BeginChild("AssetGrid", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None,
                           ImGuiWindowFlags_AlwaysVerticalScrollbar))
    {
        ImGui::EndChild();
        return;
    }

    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float text_height = ImGui::GetTextLineHeightWithSpacing();
    const float available_width = ImGui::GetContentRegionAvail().x;

    const int column_count = std::clamp(m_grid_columns, min_columns, max_columns);

    const float card_width = std::max(1.0f, (available_width - spacing * (column_count - 1)) / column_count);

    const float padding = std::min(6.0f, card_width * 0.1f);

    const float thumbnail_size = std::max(1.0f, card_width - padding * 2.0f);

    const float card_height = thumbnail_size + padding * 3.0f + text_height * 3.0f;

    int index = 0;

    for (const AssetBrowserItem& item : items)
    {
        if (!item.visible)
            continue;

        if (index % column_count != 0)
            ImGui::SameLine();

        ++index;

        push_asset_id(item.key);

        if (ImGui::InvisibleButton("##AssetCard", ImVec2(card_width, card_height)))
        {
            m_selected = item.key;
        }

        if (drag_source)
            drag_source(item.key);

        const bool hovered = ImGui::IsItemHovered();
        const bool selected = m_selected && *m_selected == item.key;

        if (ImGui::IsItemVisible())
        {
            ImDrawList* draw = ImGui::GetWindowDrawList();

            const ImVec2 min = ImGui::GetItemRectMin();
            const ImVec2 max = ImGui::GetItemRectMax();

            const ImGuiCol background = selected  ? ImGuiCol_HeaderActive
                                        : hovered ? ImGuiCol_HeaderHovered
                                                  : ImGuiCol_FrameBg;

            draw->AddRectFilled(min, max, ImGui::GetColorU32(background), 4.0f);

            if (selected)
            {
                draw->AddRect(min, max, ImGui::GetColorU32(ImGuiCol_CheckMark), 4.0f);
            }

            const ImVec2 preview_min(min.x + padding, min.y + padding);
            const ImVec2 preview_max(preview_min.x + thumbnail_size, preview_min.y + thumbnail_size);

            draw_preview(item, preview_min, preview_max, preview);

            // Status indicator.
            if (thumbnail_size >= 24.0f)
            {
                const ImVec2 indicator(preview_max.x - 9.0f, preview_min.y + 9.0f);

                draw->AddCircleFilled(indicator, 6.0f, IM_COL32(25, 25, 25, 220));

                draw->AddCircleFilled(indicator, 3.5f, ImGui::GetColorU32(item.status_color));
            }

            // Metadata.
            ImVec2 text_pos(preview_min.x, preview_max.y + padding);

            draw->PushClipRect(min, max, true);

            draw->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_Text), item.name.c_str());

            text_pos.y += text_height;

            draw->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_TextDisabled), item.subtitle.c_str());

            text_pos.y += text_height;

            draw->AddText(text_pos, ImGui::GetColorU32(item.status_color), item.detail.c_str());

            draw->PopClipRect();

            if (hovered)
                render_asset_tooltip(item, columns);
        }

        pop_asset_id();
    }

    if (index == 0)
        ImGui::TextDisabled("No assets to display.");

    ImGui::EndChild();
}

} // namespace omega_editor::widgets