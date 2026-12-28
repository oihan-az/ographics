#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/widgets/asset_icons.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/search_bar.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/icons/icons.hpp>

#include <imgui_stdlib.h>
#include <omega_editor/widgets/icon_menu.hpp>
#include <omega_editor/widgets/primary_button.hpp>
#include <exception>
#include <utility>

#include <string_view>
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace
{

using namespace omega_editor::widgets;

omega::ErasedHandle asset_id(const AssetBrowserKey& key)
{
    return {key.type, key.index, key.generation};
}

AssetBrowserKey browser_key(omega::ErasedHandle id)
{
    return {id.type, id.index, id.generation};
}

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

    const auto preview = provider ? provider(item) : AssetPreview{};
    if (preview.texture || preview.tint)
    {
        draw_asset_preview(draw, min, max, preview.texture, item.preview_aspect, preview.tint);
        return;
    }

    draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);
    const float size = std::min(max.x - min.x, max.y - min.y) * 0.48f;
    const auto icon = item.icon ? item.icon : omega_editor::icons::draw_default_component;
    icon(&draw, {(min.x + max.x - size) * 0.5f, (min.y + max.y - size) * 0.5f}, size,
         ImGui::GetColorU32(ImGuiCol_TextDisabled));
}

void render_asset_tooltip(const AssetBrowserItem& item, AssetBrowserColumns columns)
{
    ImGui::BeginTooltip();

    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());

        ImGui::TextUnformatted(item.name.c_str());
    }

    ImGui::Separator();

    if (item.show_handle)
    {
        ImGui::Text("Index: %u", item.key.index);
        ImGui::Text("Generation: %u", item.key.generation);
    }
    if (!item.detail_columns.empty())
        columns = item.detail_columns;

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
        const ImU32 color =
            ImGui::GetColorU32(selected || ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);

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

    const auto it =
        std::search(text.begin(), text.end(), query.begin(), query.end(),
                    [](unsigned char a, unsigned char b) { return to_lower_ascii(a) == to_lower_ascii(b); });

    return it != text.end();
}

bool thumbnail_size_slider(const char* id, int& value, int level_count, float width)
{
    ImGui::SetNextItemWidth(width);

    constexpr ImVec4 transparent{0.0f, 0.0f, 0.0f, 0.0f};

    constexpr float grab_min_size = 8.0f;

    // Keep native slider interaction, but hide its visuals
    ImGui::PushStyleColor(ImGuiCol_FrameBg, transparent);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, transparent);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, transparent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, transparent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, transparent);

    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, grab_min_size);

    const bool changed =
        ImGui::SliderInt(id, &value, 0, level_count - 1, "", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(5);

    if (!ImGui::IsItemVisible())
        return changed;

    // Slider geometry
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();

    const float center_y = (min.y + max.y) * 0.5f;

    // Match ImGui's integer slider grab geometry
    constexpr float grab_padding = 2.0f;

    const float slider_width = max.x - min.x - grab_padding * 2.0f;

    const float grab_width =
        std::min(slider_width, std::max(grab_min_size, slider_width / static_cast<float>(level_count)));

    const float start_x = min.x + grab_padding + grab_width * 0.5f;

    const float end_x = max.x - grab_padding - grab_width * 0.5f;

    const float t = static_cast<float>(value) / static_cast<float>(level_count - 1);

    const float handle_x = start_x + (end_x - start_x) * t;

    // Colors
    const ImU32 track_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.35f);

    const ImU32 inactive_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

    const ImU32 accent_color = ImGui::GetColorU32(active || hovered ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab);

    ImDrawList* draw = ImGui::GetWindowDrawList();

    // Background track
    draw->AddLine(ImVec2(start_x, center_y), ImVec2(end_x, center_y), track_color, 2.0f);

    // Filled track
    draw->AddLine(ImVec2(start_x, center_y), ImVec2(handle_x, center_y), accent_color, 2.0f);

    // Discrete size indicators
    for (int i = 0; i < level_count; ++i)
    {
        const float step = static_cast<float>(i) / static_cast<float>(level_count - 1);

        const float x = start_x + (end_x - start_x) * step;

        draw->AddCircleFilled(ImVec2(x, center_y), 2.0f, i <= value ? accent_color : inactive_color, 12);
    }

    // Subtle handle hover indication
    if (hovered || active)
    {
        draw->AddCircleFilled(ImVec2(handle_x, center_y), 8.0f, ImGui::GetColorU32(ImGuiCol_SliderGrab, 0.15f), 24);
    }

    // Slider handle
    draw->AddCircleFilled(ImVec2(handle_x, center_y), 4.5f, accent_color, 24);

    return changed;
}

} // namespace

namespace omega_editor::widgets
{

void AssetBrowser::render_toolbar()
{
    ImGui::PushID(this);

    constexpr float search_width = 280.0f;
    constexpr float thumbnail_slider_width = 104.0f;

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

    // Thumbnail size
    if (m_view_mode == ViewMode::Grid)
    {
        asset_toolbar_same_line(thumbnail_slider_width);

        thumbnail_size_slider("##ThumbnailSize", m_thumbnail_size_index, static_cast<int>(thumbnail_sizes.size()),
                              thumbnail_slider_width);

        ImGui::SetItemTooltip("Thumbnail size: approximately %.0f px", thumbnail_sizes[m_thumbnail_size_index]);
    }

    render_create_menu();

    ImGui::PopID();
}

std::optional<AssetBrowserKey> AssetBrowser::render(const std::vector<AssetBrowserItem>& items,
                                                    AssetBrowserColumns columns,
                                                    std::optional<AssetBrowserKey> selection,
                                                    const AssetPreviewProvider& preview,
                                                    const AssetDragSource& drag_source)
{
    ImGui::PushID(this);

    render_rename();

    if (m_authored_asset)
        selection = m_authored_asset;

    std::vector<const AssetBrowserItem*> visible;
    visible.reserve(items.size());
    for (const auto& item : items)
        if (is_visible(item))
            visible.push_back(&item);

    if (visible.empty())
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

    std::sort(visible.begin(), visible.end(), [](const auto* a, const auto* b)
              { return std::tie(a->name, a->key.type, a->key.index) < std::tie(b->name, b->key.type, b->key.index); });

    switch (m_view_mode)
    {
    case ViewMode::List:

        render_list(visible, columns, selection, preview, drag_source);
        break;

    case ViewMode::Grid:
        render_grid(visible, columns, selection, preview, drag_source);
        break;
    }

    ImGui::PopID();

    return selection;
}

void AssetBrowser::render_list(std::span<const AssetBrowserItem* const> items, AssetBrowserColumns columns,
                               std::optional<AssetBrowserKey>& selection, const AssetPreviewProvider& preview,
                               const AssetDragSource& drag_source)
{
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                      ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                      ImGuiTableFlags_SizingStretchProp;

    const int column_count = static_cast<int>(columns.size()) + 1;

    if (!ImGui::BeginTable(columns.empty() ? "AssetList" : columns.front(), column_count, flags))
        return;

    ImGui::TableSetupColumn("Asset", ImGuiTableColumnFlags_WidthStretch, 1.5f);

    for (const char* column : columns)
    {
        ImGui::TableSetupColumn(column, ImGuiTableColumnFlags_WidthStretch);
    }

    ImGui::TableSetupScrollFreeze(0, 1);

    {
        const fonts::ScopedFont font(fonts::medium());

        ImGui::TableHeadersRow();
    }

    constexpr float preview_size = 32.0f;

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(items.size()));
    while (clipper.Step())
    {
        for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index)
        {
            auto item = *items[index];
            push_asset_id(item.key);

            ImGui::TableNextRow();
            if (m_item_details)
                m_item_details(item, false);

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
                    const fonts::ScopedFont font(fonts::medium());

                    if (ImGui::Selectable(item.name.c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick,
                                          ImVec2(0.0f, preview_size)))
                    {
                        selection = item.key;
                    }
                }

                render_item_actions(item, drag_source);

                if (ImGui::IsItemHovered())
                {
                    if (m_item_details)
                        m_item_details(item, true);
                    render_asset_tooltip(item, columns);
                }
                render_context(item, selection);
            }

            const auto& cells = item.summary_cells.empty() ? item.cells : item.summary_cells;
            for (int i = 0; i < column_count - 1; ++i)
            {
                if (!ImGui::TableSetColumnIndex(i + 1))
                    continue;

                if (static_cast<size_t>(i) >= cells.size())
                    continue;

                const auto& cell = cells[i];

                if (cell.color)
                    ImGui::TextColored(*cell.color, "%s", cell.text.c_str());
                else
                    ImGui::TextUnformatted(cell.text.c_str());
            }

            pop_asset_id();
        }
    }

    ImGui::EndTable();
}

void AssetBrowser::render_grid(std::span<const AssetBrowserItem* const> items, AssetBrowserColumns columns,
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
    const float available_width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    constexpr float preferred_padding = 6.0f;

    // Desired thumbnail and card dimensions
    const float preferred_thumbnail_size = thumbnail_sizes[m_thumbnail_size_index];
    const float preferred_card_width = preferred_thumbnail_size + preferred_padding * 2.0f;

    // Calculate the closest suitable number of columns
    const int column_count =
        std::max(1, static_cast<int>(std::round((available_width + spacing) / (preferred_card_width + spacing))));

    // Distribute the entire available width equally
    const float card_width =
        std::max(1.0f, (available_width - spacing * (column_count - 1)) / static_cast<float>(column_count));
    const float padding = std::min(preferred_padding, card_width * 0.1f);
    const float thumbnail_size = std::max(1.0f, card_width - padding * 2.0f);
    const float card_height = thumbnail_size + padding * 3.0f + text_height * 3.0f;

    const int count = static_cast<int>(items.size());
    ImGuiListClipper clipper;
    clipper.Begin((count + column_count - 1) / column_count, card_height + ImGui::GetStyle().ItemSpacing.y);
    while (clipper.Step())
    {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
        {
            const int first = row * column_count;
            const int last = std::min(first + column_count, count);
            for (int index = first; index < last; ++index)
            {
                if (index != first)
                    ImGui::SameLine();
                auto item = *items[index];
                push_asset_id(item.key);

                if (ImGui::InvisibleButton("##AssetCard", ImVec2(card_width, card_height)))
                {
                    selection = item.key;
                }

                render_item_actions(item, drag_source);

                const bool hovered = ImGui::IsItemHovered();

                const bool selected = selection && *selection == item.key;

                if (ImGui::IsItemVisible())
                {
                    if (m_item_details)
                        m_item_details(item, hovered);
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
                    draw->AddText(fonts::medium(), ImGui::GetFontSize(), text_pos, ImGui::GetColorU32(ImGuiCol_Text),
                                  item.name.c_str());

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

                render_context(item, selection);
                pop_asset_id();
            }
        }
    }

    ImGui::EndChild();
}

void AssetBrowser::set_authoring(AssetAuthoringRegistry& authoring, AssetCategory category)
{
    m_authoring = &authoring;
    m_category = std::move(category);
}

std::optional<AssetBrowserKey> AssetBrowser::take_authored_asset()
{
    return std::exchange(m_authored_asset, std::nullopt);
}

void AssetBrowser::render_create_menu()
{
    if (!m_authoring || !m_category || !m_authoring->is_open())
        return;

    const auto& entries = m_authoring->entries();
    const auto creatable = [this](const auto& entry)
    {
        return entry.second.create && !m_category(entry.first).empty();
    };
    if (std::none_of(entries.begin(), entries.end(), creatable))
        return;

    asset_toolbar_same_line(ImGui::GetFrameHeight());
    if (icon_button("##CreateAsset", icons::draw_plus, "Create asset"))
        ImGui::OpenPopup("CreateAsset");

    if (!ImGui::BeginPopup("CreateAsset"))
        return;

    std::map<std::string_view, std::vector<std::pair<std::type_index, std::string_view>>> groups;
    for (const auto& entry : entries)
        if (creatable(entry))
            groups[m_category(entry.first)].emplace_back(entry.first, entry.second.name);

    for (auto& [category, actions] : groups)
    {
        ImGui::SeparatorText(category.data());
        std::sort(actions.begin(), actions.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
        for (const auto& [type, name] : actions)
        {
            ImGui::PushID(type.name());
            if (icon_menu_item(name.data(), icons::draw_plus))
            {
                try
                {
                    m_authored_asset = browser_key(m_authoring->create(type));
                    clear_search();
                }
                catch (const std::exception& error)
                {
                    m_action_error = error.what();
                }
            }
            ImGui::PopID();
        }
    }
    ImGui::EndPopup();
}

void AssetBrowser::render_context(const AssetBrowserItem& item, std::optional<AssetBrowserKey>& selection)
{
    const bool custom_context = m_context && item.has_context;
    const bool can_open = custom_context || (m_authoring && item.has_context);
    if (can_open && ImGui::BeginPopupContextItem("AssetActions"))
    {
        const bool editable = m_authoring && m_authoring->can_edit(asset_id(item.key));
        if (custom_context)
            m_context(item.key);
        if (!editable)
        {
            ImGui::EndPopup();
            return;
        }
        if (icon_menu_item("Rename...", icons::draw_rename))
        {
            m_rename_key = item.key;
            m_rename_name = item.name;
            m_action_error.clear();
        }
        if (m_authoring->can_duplicate(asset_id(item.key)) && icon_menu_item("Duplicate", icons::draw_copy))
        {
            try
            {
                m_authored_asset = browser_key(m_authoring->duplicate(asset_id(item.key)));
                selection = m_authored_asset;
                clear_search();
            }
            catch (const std::exception& error)
            {
                m_action_error = error.what();
            }
        }
        if (ImGui::IsWindowAppearing() || m_delete_key != item.key)
        {
            m_delete_key = item.key;
            m_delete_block_reason = m_authoring->delete_block_reason(asset_id(item.key));
        }

        // Keep the menu open if the asset became referenced before Delete was activated
        ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
        const bool remove = icon_menu_item("Delete", icons::draw_delete, m_delete_block_reason.empty());
        ImGui::PopItemFlag();
        if (remove)
        {
            try
            {
                m_authoring->erase(asset_id(item.key));
                if (selection == item.key)
                    selection.reset();
                ImGui::CloseCurrentPopup();
            }
            catch (const std::exception& error)
            {
                m_delete_block_reason = error.what();
            }
        }
        if (!m_delete_block_reason.empty() &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_DelayShort))
            ImGui::SetTooltip("%s", m_delete_block_reason.c_str());

        ImGui::EndPopup();
    }
}

void AssetBrowser::render_rename()
{
    if (m_rename_key && !ImGui::IsPopupOpen("Rename Asset"))
        ImGui::OpenPopup("Rename Asset");
    if (ImGui::BeginPopupModal("Rename Asset", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::SetNextItemWidth(320.0f);
        if (ImGui::IsWindowAppearing())
            ImGui::SetKeyboardFocusHere();
        const bool enter = ImGui::InputText("##Name", &m_rename_name,
                                            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        if (!m_action_error.empty())
            ImGui::TextWrapped("%s", m_action_error.c_str());
        if (primary_button("Rename", ImVec2(100, 0)) || enter)
        {
            try
            {
                m_authoring->rename(asset_id(*m_rename_key), m_rename_name);
                m_rename_key.reset();
                m_action_error.clear();
                ImGui::CloseCurrentPopup();
            }
            catch (const std::exception& error)
            {
                m_action_error = error.what();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0)))
        {
            m_rename_key.reset();
            m_action_error.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (!m_rename_key && !m_action_error.empty())
        ImGui::OpenPopup("Asset Operation Failed");
    if (ImGui::BeginPopupModal("Asset Operation Failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextWrapped("%s", m_action_error.c_str());
        if (ImGui::Button("OK"))
        {
            m_action_error.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void AssetBrowser::set_item_actions(ItemAction activate, ItemAction context)
{
    m_activate = std::move(activate);
    m_context = std::move(context);
}

void AssetBrowser::render_item_actions(const AssetBrowserItem& item, const AssetDragSource& drag_source)
{
    if (m_activate && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        m_activate(item.key);

    if (drag_source)
    {
        const ImGuiID source_id = ImGui::GetItemID();
        drag_source(item.key);
        const auto* payload = ImGui::GetDragDropPayload();
        if (payload && payload->SourceId == source_id)
        {
            m_drag_source_id = source_id;
            m_dragged_asset = item.key;
        }
    }
}

std::optional<AssetBrowserKey> AssetBrowser::dragged_asset() const
{
    const auto* payload = ImGui::GetDragDropPayload();
    return payload && payload->SourceId == m_drag_source_id ? m_dragged_asset : std::nullopt;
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
