#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/search_bar.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/icons/icons.hpp>

#include <imgui_stdlib.h>

#include <string_view>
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

    auto color = item.preview_color;

    // Rendered thumbnails must not be tinted.
    if (texture && !item.preview_texture)
        color.reset();

    draw_asset_preview(draw, min, max, texture, item.preview_aspect, color);
}

void render_asset_tooltip(const AssetBrowserItem& item, std::initializer_list<const char*> columns)
{
    ImGui::BeginTooltip();

    {
        const omega_editor::Fonts::ScopedFont font(omega_editor::Fonts::semibold());

        ImGui::TextUnformatted(item.name.c_str());
    }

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

bool view_mode_button(const char* id, const char* tooltip, omega_editor::icons::DrawIcon icon, bool selected)
{
    const float button_size = ImGui::GetFrameHeight();

    if (selected)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
    }
    else
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    }

    const bool clicked = ImGui::Button(id, ImVec2(button_size, button_size));

    ImGui::PopStyleColor(selected ? 3 : 1);

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const float icon_size = button_size * 0.58f;
        const ImVec2 position{(min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f};
        const ImU32 color = ImGui::GetColorU32(selected || ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);

        icon(ImGui::GetWindowDrawList(), position, icon_size, color);
    }

    ImGui::SetItemTooltip("%s", tooltip);

    return clicked;
}

constexpr unsigned char to_lower_ascii(unsigned char character)
{
    if (character >= 'A' && character <= 'Z')
        return character + ('a' - 'A');

    return character;
}

bool contains_ignore_case(std::string_view text, std::string_view query)
{
    if (query.empty())
        return true;

    const auto it = std::search(text.begin(), text.end(), query.begin(), query.end(),
                    [](unsigned char a, unsigned char b) { return to_lower_ascii(a) == to_lower_ascii(b); });

    return it != text.end();
}

} // namespace

namespace omega_editor::widgets
{

void AssetBrowser::render_toolbar()
{
    ImGui::PushID(this);

    constexpr float search_width = 280.0f;
    constexpr float grid_slider_width = 100.0f;

    const float button_size = ImGui::GetFrameHeight();

    // Search

    ImGui::BeginGroup();

    search_bar("AssetSearch", "Search assets...", m_search_query, search_width);

    ImGui::EndGroup();

    // List view

    asset_toolbar_same_line(button_size);

    if (view_mode_button("##ListView", "List view", icons::draw_list, m_view_mode == ViewMode::List))
    {
        m_view_mode = ViewMode::List;
    }

    // Grid view

    asset_toolbar_same_line(button_size, 2.0f);

    if (view_mode_button("##GridView", "Grid view", icons::draw_grid, m_view_mode == ViewMode::Grid))
    {
        m_view_mode = ViewMode::Grid;
    }

    // Grid configuration

    if (m_view_mode == ViewMode::Grid)
    {
        asset_toolbar_same_line(grid_slider_width);

        ImGui::SetNextItemWidth(grid_slider_width);

        ImGui::SliderInt("##GridColumns", &m_grid_columns, min_columns, max_columns, "%d columns",
                         ImGuiSliderFlags_AlwaysClamp);

        ImGui::SetItemTooltip("Number of assets per row");
    }

    ImGui::PopID();
}

std::optional<AssetBrowserKey> AssetBrowser::render(const std::vector<AssetBrowserItem>& items,
                                                    std::initializer_list<const char*> columns,
                                                    std::optional<AssetBrowserKey> selection,
                                                    const AssetPreviewProvider& preview,
                                                    const AssetDragSource& drag_source)
{
    ImGui::PushID(this);

    const bool has_visible_assets = std::any_of(items.begin(), items.end(), [this](const AssetBrowserItem& item) { return is_visible(item); });
    if (!has_visible_assets)
    {
        if (items.empty())
        {
            ImGui::TextDisabled("No registered assets.");
        }
        else if (!m_search_query.empty())
        {
            ImGui::TextDisabled("No assets match the current search.");
        }
        else
        {
            ImGui::TextDisabled("No assets match the current filters.");
        }

        ImGui::PopID();

        return selection;
    }

    switch (m_view_mode)
    {
    case ViewMode::List:

        render_list(items, columns, selection, preview, drag_source);
        break;

    case ViewMode::Grid:
        render_grid(items, columns, selection, preview, drag_source);
        break;
    }

    ImGui::PopID();

    return selection;
}

void AssetBrowser::render_list(const std::vector<AssetBrowserItem>& items, std::initializer_list<const char*> columns,
                               std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                               const AssetDragSource& drag_source)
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

    {
        const Fonts::ScopedFont font(Fonts::medium());

        ImGui::TableHeadersRow();
    }

    constexpr float preview_size = 32.0f;

    for (const AssetBrowserItem& item : items)
    {
        if (!is_visible(item))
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

            const bool selected = selection && *selection == item.key;

            {
                const Fonts::ScopedFont font(Fonts::medium());

                if (ImGui::Selectable(item.name.c_str(), selected, ImGuiSelectableFlags_None, ImVec2(0.0f, preview_size)))
                {
                    selection = item.key;
                }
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
                               std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                               const AssetDragSource& drag_source)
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
        if (!is_visible(item))
            continue;

        if (index % column_count != 0)
            ImGui::SameLine();

        ++index;

        push_asset_id(item.key);

        if (ImGui::InvisibleButton("##AssetCard", ImVec2(card_width, card_height)))
        {
            selection = item.key;
        }

        if (drag_source)
            drag_source(item.key);

        const bool hovered = ImGui::IsItemHovered();

        const bool selected = selection && *selection == item.key;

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

            // Status indicator
            if (thumbnail_size >= 24.0f)
            {
                const ImVec2 indicator(preview_max.x - 9.0f, preview_min.y + 9.0f);

                draw->AddCircleFilled(indicator, 6.0f, IM_COL32(25, 25, 25, 220));

                draw->AddCircleFilled(indicator, 3.5f, ImGui::GetColorU32(item.status_color));
            }

            // Metadata
            ImVec2 text_pos(preview_min.x, preview_max.y + padding);

            draw->PushClipRect(min, max, true);

            // Asset name
            draw->AddText(Fonts::medium(), ImGui::GetFontSize(), text_pos, ImGui::GetColorU32(ImGuiCol_Text), item.name.c_str());

            // Asset subtitle
            text_pos.y += text_height;

            draw->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_TextDisabled), item.subtitle.c_str());

            // Asset detail
            text_pos.y += text_height;

            draw->AddText(text_pos, ImGui::GetColorU32(item.status_color), item.detail.c_str());

            draw->PopClipRect();

            if (hovered)
                render_asset_tooltip(item, columns);
        }

        pop_asset_id();
    }

    ImGui::EndChild();
}

void AssetBrowser::clear_search()
{
    m_search_query.clear();
}

bool AssetBrowser::is_visible(const AssetBrowserItem& item) const
{
    return item.visible && contains_ignore_case(item.name, m_search_query);
}

} // namespace omega_editor::widgets