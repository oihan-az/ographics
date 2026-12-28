#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/widgets/entity_drag_drop.hpp>
#include <omega_editor/widgets/prefab_drag_drop.hpp>
#include <omega_editor/asset_authoring/authorers/prefab_authoring.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <exception>
#include <omega_editor/widgets/search_bar.hpp>
#include <omega_editor/widgets/unsaved_status.hpp>

#include <omega_ecs/entity/entity_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega/engine/engine.hpp>

#include <imgui.h>

#include <algorithm>
#include <string_view>
#include <utility>
#include <variant>

namespace omega_editor
{

namespace
{

bool is_in_subtree(omega::HierarchySystem& hierarchy, omega::Entity root, omega::Entity entity)
{
    if (root == entity)
        return true;

    for (omega::Entity child : hierarchy.get_children(root))
    {
        if (is_in_subtree(hierarchy, child, entity))
            return true;
    }

    return false;
}

icons::DrawIcon resolve_entity_icon(omega::Entity entity, omega::ComponentSystem& components,
                                    ComponentEditorRegistry& component_editors)
{
    if (components.has<omega::PrefabConnection>(entity))
        return icons::draw_prefab;

    icons::DrawIcon icon = icons::draw_entity;

    int highest_priority = 0;

    for (const ComponentEditor& editor : component_editors.editors())
    {
        if (!editor.icon)
            continue;

        if (editor.icon_priority <= highest_priority)
            continue;

        if (!editor.has(entity, components))
            continue;

        icon = editor.icon;
        highest_priority = editor.icon_priority;
    }

    return icon;
}

char lowercase_ascii(char value)
{
    if (value >= 'A' && value <= 'Z')
        return static_cast<char>(value + ('a' - 'A'));

    return value;
}

bool matches_search(std::string_view name, std::string_view query)
{
    if (query.empty())
        return true;

    const auto it = std::search(name.begin(), name.end(), query.begin(), query.end(),
                                [](char a, char b) { return lowercase_ascii(a) == lowercase_ascii(b); });

    return it != name.end();
}

bool entity_menu_item(const char* label, omega_editor::icons::DrawIcon icon, float width,
                      const char* shortcut = nullptr, bool enabled = true)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    const float icon_size = ImGui::GetTextLineHeight() + 2.0f;
    const float row_height = ImGui::GetFrameHeight() + 2.0f;

    const float padding = style.FramePadding.x;
    const float spacing = style.ItemInnerSpacing.x;

    ImGui::PushID(label);

    ImGui::BeginDisabled(!enabled);

    const bool pressed = ImGui::Selectable("##MenuItem", false, ImGuiSelectableFlags_None, ImVec2(width, row_height));

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        ImDrawList* draw = ImGui::GetWindowDrawList();

        const float center_y = (min.y + max.y) * 0.5f;

        const float text_y = center_y - ImGui::GetTextLineHeight() * 0.5f;

        const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_Text);

        const ImU32 secondary_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

        float x = min.x + padding;

        draw->PushClipRect(min, max, true);

        // Action icon
        if (icon)
        {
            icon(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, secondary_color);
        }

        x += icon_size + spacing;

        // Action label
        draw->AddText(ImVec2(x, text_y), text_color, label);

        // Keyboard shortcut
        if (shortcut)
        {
            const float shortcut_width = ImGui::CalcTextSize(shortcut).x;

            draw->AddText(ImVec2(max.x - padding - shortcut_width, text_y), secondary_color, shortcut);
        }

        draw->PopClipRect();
    }

    ImGui::EndDisabled();
    ImGui::PopID();

    return pressed;
}

} // namespace

HierarchyPanel::HierarchyPanel(omega::Engine& engine, SceneDocument& document, EditorSelection& selection,
                               omega::Entity& excluded_entity, ComponentEditorRegistry& registry,
                               AssetAuthoringRegistry& authoring, AssetSelectionRegistry& asset_selection)
    : m_authoring(authoring),
      m_asset_selection(asset_selection),
      m_engine(engine),
      m_scene_document(document),
      m_selection(selection),
      m_excluded_entity(excluded_entity),
      m_registry(registry)
{
}

EditingWorld HierarchyPanel::world() const
{
    if (m_editing_world)
        return *m_editing_world;
    return {m_engine.entities(),   m_engine.components(), m_engine.events(), m_engine.hierarchy(),
            m_engine.transforms(), m_engine.cameras(),    m_scene_document,  m_excluded_entity};
}

void HierarchyPanel::set_editing_world(EditingWorld world, bool prefab_mode)
{
    m_editing_world.emplace(world);
    m_prefab_mode = prefab_mode;
    m_rename.cancel();
    m_rename_request.reset();
    m_pending_delete.reset();
    m_pending_reparent.reset();
    m_pending_prefab_capture.reset();
    m_pending_prefab_disconnect.reset();
    m_pending_prefab_instantiation.reset();
    m_open_after_drop.reset();
}

omega::Entity HierarchyPanel::selected_entity() const
{
    if (const auto* entity = std::get_if<omega::Entity>(&m_selection.get()))
    {
        return *entity;
    }

    return {};
}

const char* HierarchyPanel::title() const
{
    return "Hierarchy";
}

void HierarchyPanel::set_scene_state(std::string_view name, bool dirty)
{
    m_scene_name = name;
    m_scene_dirty = dirty;
}

void HierarchyPanel::render_toolbar()
{
    const float button_size = ImGui::GetFrameHeight();

    {
        const fonts::ScopedFont font(fonts::medium());

        ImGui::AlignTextToFramePadding();
        const auto& style = ImGui::GetStyle();
        const float status_width = widgets::unsaved_status_width();
        const float reserved =
            button_size + style.ItemSpacing.x + (m_scene_dirty ? status_width + style.ItemInnerSpacing.x : 0.0f);
        const float max_width = std::max(0.0f, ImGui::GetContentRegionAvail().x - reserved);
        std::string label = m_scene_name;
        const bool truncated = ImGui::CalcTextSize(label.c_str()).x > max_width;
        if (truncated)
        {
            const float ellipsis_width = ImGui::CalcTextSize("...").x;
            while (!label.empty() && ImGui::CalcTextSize(label.c_str()).x + ellipsis_width > max_width)
            {
                size_t end = label.size() - 1;
                while (end > 0 && (static_cast<unsigned char>(label[end]) & 0xC0u) == 0x80u)
                    --end;
                label.resize(end);
            }
            if (ellipsis_width <= max_width)
                label += "...";
        }
        ImGui::TextUnformatted(label.c_str());
        if (truncated)
            ImGui::SetItemTooltip("%s", m_scene_name.c_str());

        if (m_scene_dirty)
        {
            ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
            widgets::unsaved_status(button_size, m_prefab_mode ? "Unapplied prefab edits"
                                                               : "Unsaved scene changes - Ctrl+S to save all");
        }
    }

    if (m_prefab_mode)
        return;

    ImGui::SameLine();

    // Align the button to the right edge
    const float available_width = ImGui::GetContentRegionAvail().x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available_width - button_size));

    if (ImGui::Button("##CreateEntity", ImVec2(button_size, button_size)))
    {
        try
        {
            world().document.create_entity();
        }
        catch (const std::exception& error)
        {
            m_prefab_error = error.what();
        }
    }

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const float icon_size = ImGui::GetTextLineHeight();

        const ImVec2 icon_position((min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f);

        icons::draw_plus(ImGui::GetWindowDrawList(), icon_position, icon_size, ImGui::GetColorU32(ImGuiCol_Text));
    }

    ImGui::SetItemTooltip("Create entity");
}

void HierarchyPanel::render()
{
    omega::HierarchySystem& hierarchy = world().hierarchy;

    render_toolbar();

    ImGui::Spacing();

    // Search
    if (widgets::search_bar("EntitySearch", "Search entities...", m_search_query))
    {
        m_rename.cancel();
        m_rename_request.reset();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    rebuild_search_results(hierarchy);

    const omega::Entity selected = selected_entity();

    // Cancel a rename when the selection changes
    if (!m_rename.active(selected) || !world().entities.is_alive(selected))
    {
        m_rename.cancel();
    }

    // Process pending rename request
    if (const auto requested = std::exchange(m_rename_request, std::nullopt))
    {
        if (*requested == selected && world().entities.is_alive(*requested) && is_entity_visible(*requested))
        {
            m_rename.begin(*requested, world().components);
        }
    }

    m_rename_rendered = false;

    // Root drop target layout
    const ImGuiPayload* payload = ImGui::GetDragDropPayload();

    const bool dragging_to_hierarchy = (payload && payload->IsDataType("ENTITY")) || widgets::is_dragging_prefab();

    const float available_height = ImGui::GetContentRegionAvail().y;

    const float footer_height = ImGui::GetFrameHeight() + 12.0f;

    const bool has_drop_space = available_height - m_tree_content_height >= footer_height;

    const bool show_footer = dragging_to_hierarchy && !has_drop_space;

    const float reserved_height = show_footer ? footer_height + ImGui::GetStyle().ItemSpacing.y : 0.0f;

    // Scrollable entity tree
    if (ImGui::BeginChild("##EntityTree", ImVec2(0.0f, -reserved_height), ImGuiChildFlags_None))
    {
        const float horizontal_spacing = ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(horizontal_spacing, 2.0f));

        const float tree_start_y = ImGui::GetCursorPosY();

        bool has_entities = false;

        for (omega::Entity entity : world().entities)
        {
            if (!is_entity_visible(entity))
                continue;

            if (hierarchy.has_parent(entity))
                continue;

            has_entities = true;

            render_entity(entity, hierarchy, 0);
        }

        m_tree_content_height = ImGui::GetCursorPosY() - tree_start_y + tree_start_y * 2.0f;

        render_empty_space(has_entities, dragging_to_hierarchy && !show_footer);

        ImGui::PopStyleVar();
    }

    ImGui::EndChild();

    // Cancel renaming if the edited row is no longer visible
    if (m_rename.active() && !m_rename_rendered)
        m_rename.cancel();

    if (show_footer)
        render_empty_space(true, true);

    apply_pending_actions();

    if (!m_prefab_error.empty())
        ImGui::OpenPopup("Prefab Error");
    if (ImGui::BeginPopupModal("Prefab Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextWrapped("%s", m_prefab_error.c_str());
        if (ImGui::Button("Close"))
        {
            m_prefab_error.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void HierarchyPanel::render_entity(omega::Entity entity, omega::HierarchySystem& hierarchy, int depth)
{
    if (!is_entity_visible(entity))
        return;

    const auto& children = hierarchy.get_children(entity);

    const bool searching = !m_search_query.empty();

    const bool has_children =
        std::any_of(children.begin(), children.end(), [this](omega::Entity child) { return is_entity_visible(child); });

    ImGui::PushID(static_cast<int>(entity.index));
    ImGui::PushID(static_cast<int>(entity.generation));

    // Expansion state
    ImGuiStorage* storage = ImGui::GetStateStorage();

    const ImGuiID open_id = ImGui::GetID("##Opened");

    if (m_open_after_drop && *m_open_after_drop == entity && has_children)
    {
        storage->SetBool(open_id, true);

        m_open_after_drop.reset();
    }

    bool opened = has_children && (searching || storage->GetBool(open_id, false));

    // Row layout
    const ImGuiStyle& style = ImGui::GetStyle();

    const float row_height = ImGui::GetFrameHeight() + 2.0f;
    const float icon_size = ImGui::GetTextLineHeight() + 2.0f;

    const float padding = style.FramePadding.x;
    const float spacing = style.ItemInnerSpacing.x;

    const float indent_step = icon_size + spacing;
    const float indentation = depth * indent_step;

    const float row_width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const ImVec2 row_min = ImGui::GetCursorScreenPos();
    const ImVec2 row_max(row_min.x + row_width, row_min.y + row_height);

    const float center_y = (row_min.y + row_max.y) * 0.5f;
    const float content_x = row_min.x + padding + indentation;

    const float name_x = content_x + (icon_size + spacing) * 2.0f;

    const ImVec2 disclosure_min(content_x, row_min.y);
    const ImVec2 disclosure_max(content_x + icon_size + spacing, row_max.y);

    const bool renaming = m_rename.active(entity);

    const bool was_selected = selected_entity() == entity;

    // Row interaction
    if (renaming)
    {
        // Reserve the usual row space without creating
        // a selectable behind the rename input
        ImGui::Dummy(ImVec2(row_width, row_height));
    }
    else
    {
        const bool pressed =
            ImGui::Selectable("##EntityRow", was_selected, ImGuiSelectableFlags_None, ImVec2(row_width, row_height));

        if (pressed)
        {
            const bool disclosure_clicked = has_children && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                                            ImGui::IsMouseHoveringRect(disclosure_min, disclosure_max);

            if (disclosure_clicked)
            {
                // Search results remain expanded without
                // modifying the stored expansion state
                if (!searching)
                {
                    opened = !opened;
                    storage->SetBool(open_id, opened);
                }
            }
            else
            {
                m_selection.set(entity);
            }
        }
    }

    const bool selected = selected_entity() == entity;

    const bool row_visible = ImGui::IsItemVisible();

    // Row presentation
    if (row_visible)
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        draw->PushClipRect(row_min, row_max, true);

        // The rename row has no Selectable background
        if (renaming && selected)
        {
            draw->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
        }

        // Selection accent
        if (selected)
        {
            constexpr float accent_width = 3.0f;
            constexpr float inset_x = 3.0f;
            constexpr float inset_y = 5.0f;

            draw->AddRectFilled(ImVec2(row_min.x + inset_x, row_min.y + inset_y),
                                ImVec2(row_min.x + inset_x + accent_width, row_max.y - inset_y),
                                ImGui::GetColorU32(ImGuiCol_CheckMark), accent_width * 0.5f);
        }

        float x = content_x;

        // Disclosure arrow
        if (has_children)
        {
            icons::draw_disclosure(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, opened,
                                   ImGui::GetColorU32(ImGuiCol_TextDisabled));
        }

        x += icon_size + spacing;

        // Component-aware entity icon
        resolve_entity_icon(entity, world().components,
                            m_registry)(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size,
                                        ImGui::GetColorU32(selected ? ImGuiCol_Text : ImGuiCol_TextDisabled));

        // Entity name
        if (!renaming)
        {
            const fonts::ScopedFont font(selected ? fonts::semibold() : fonts::medium());

            const std::string name = entity_display_name(entity, world().components);

            const float text_height = ImGui::GetTextLineHeight();

            draw->AddText(ImVec2(name_x, center_y - text_height * 0.5f), ImGui::GetColorU32(ImGuiCol_Text),
                          name.c_str());
        }

        draw->PopClipRect();
    }

    if (renaming)
    {
        // Inline rename input
        if (row_visible && name_x < row_max.x - padding)
        {
            const ImVec2 next_position = ImGui::GetCursorScreenPos();

            const float input_height = ImGui::GetFrameHeight();

            const float input_width = std::max(1.0f, row_max.x - name_x - padding);

            ImGui::SetCursorScreenPos(ImVec2(name_x, center_y - input_height * 0.5f));

            m_rename_rendered = true;

            m_rename.render(input_width, [this](omega::Entity target, const std::string& name)
                            { return world().document.rename(target, name); });

            // Continue layout below the original row
            ImGui::SetCursorScreenPos(next_position);
        }
    }
    else
    {
        // F2 - rename selected entity
        if (selected && row_visible && !m_rename.active() && ImGui::IsWindowFocused() && !ImGui::IsAnyItemActive() &&
            ImGui::IsKeyPressed(ImGuiKey_F2, false))
        {
            m_rename_request = entity;
        }

        // Drag source
        if (!m_prefab_mode && ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(widgets::entity_payload_type, &entity, sizeof(entity));

            {
                const fonts::ScopedFont font(fonts::medium());

                const float preview_icon_size = ImGui::GetTextLineHeight();

                ImGui::Dummy(ImVec2(preview_icon_size, preview_icon_size));

                resolve_entity_icon(entity, world().components, m_registry)(ImGui::GetWindowDrawList(),
                                                                            ImGui::GetItemRectMin(), preview_icon_size,
                                                                            ImGui::GetColorU32(ImGuiCol_Text));

                ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);

                const std::string name = entity_display_name(entity, world().components);

                ImGui::TextUnformatted(name.c_str());
            }

            ImGui::EndDragDropSource();
        }

        // Drop target
        accept_drop(entity);

        // Context menu
        if (ImGui::BeginPopupContextItem("EntityContextMenu"))
        {
            m_selection.set(entity);

            const ImGuiStyle& style = ImGui::GetStyle();

            const float icon_size = ImGui::GetTextLineHeight() + 2.0f;

            // Calculate a common width for all menu items
            const float max_label_width =
                std::max({ImGui::CalcTextSize("Rename").x, ImGui::CalcTextSize("Create Prefab").x,
                          ImGui::CalcTextSize("Disconnect Prefab").x, ImGui::CalcTextSize("Delete Entity").x,
                          ImGui::CalcTextSize("Delete Hierarchy").x});

            const float shortcut_width = ImGui::CalcTextSize("F2").x;

            const float menu_width = style.FramePadding.x * 2.0f + icon_size + style.ItemInnerSpacing.x +
                                     max_label_width + style.ItemSpacing.x * 3.0f + shortcut_width;

            // Rename
            if (entity_menu_item("Rename", icons::draw_rename, menu_width, "F2"))
            {
                m_rename_request = entity;
            }

            ImGui::Separator();

            if (entity_menu_item("Create Prefab", icons::draw_prefab, menu_width, nullptr, can_create_prefab(entity)))
                m_pending_prefab_capture = entity;
            if (world().components.has<omega::PrefabConnection>(entity) &&
                entity_menu_item("Disconnect Prefab", icons::draw_delete, menu_width))
                m_pending_prefab_disconnect = entity;

            ImGui::Separator();

            // Delete only the selected entity
            if (entity_menu_item("Delete Entity", icons::draw_delete, menu_width, nullptr, !m_prefab_mode))
            {
                m_pending_delete = PendingDelete{entity, DeleteMode::Entity};
            }

            // Delete the complete subtree
            if (entity_menu_item("Delete Hierarchy", icons::draw_delete_hierarchy, menu_width, nullptr,
                                 !m_prefab_mode && !children.empty()))
            {
                m_pending_delete = PendingDelete{entity, DeleteMode::Hierarchy};
            }

            ImGui::EndPopup();
        }
    }

    ImGui::PopID();
    ImGui::PopID();

    // Render visible descendants
    if (opened)
    {
        for (omega::Entity child : children)
        {
            render_entity(child, hierarchy, depth + 1);
        }
    }
}

void HierarchyPanel::render_empty_space(bool has_entities, bool show_root_hint)
{
    const ImVec2 available = ImGui::GetContentRegionAvail();

    if (available.x <= 0.0f || available.y <= 0.0f)
        return;

    ImGui::InvisibleButton("##HierarchyDropTarget", available);

    // Deselect when clicking empty space
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        if (std::holds_alternative<omega::Entity>(m_selection.get()))
            m_selection.clear();
    }

    const ImGuiPayload* active_payload = ImGui::GetDragDropPayload();

    const bool dragging_entity = active_payload && active_payload->IsDataType("ENTITY");
    const bool dragging_asset = widgets::is_dragging_prefab();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    // Contextual empty-space presentation
    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        const char* message = nullptr;

        if ((dragging_entity || dragging_asset) && show_root_hint)
        {
            message = dragging_asset ? "Drop here to instantiate at root" : "Drop here to move to root";

            const ImVec2 border_min(min.x + 2.0f, min.y + 2.0f);

            const ImVec2 border_max(max.x - 2.0f, max.y - 2.0f);

            if (available.x > 4.0f && available.y > 4.0f)
            {
                draw->AddRect(border_min, border_max, ImGui::GetColorU32(ImGuiCol_Border),
                              ImGui::GetStyle().FrameRounding);
            }
        }
        else if (!has_entities)
        {
            message = m_search_query.empty() ? "No entities to display" : "No matching entities";
        }

        if (message)
        {
            const fonts::ScopedFont font(fonts::medium());

            const ImVec2 text_size = ImGui::CalcTextSize(message);

            const ImVec2 text_position((min.x + max.x - text_size.x) * 0.5f, (min.y + max.y - text_size.y) * 0.5f);

            draw->PushClipRect(min, max, true);

            draw->AddText(text_position, ImGui::GetColorU32(ImGuiCol_TextDisabled), message);

            draw->PopClipRect();
        }
    }

    // Root drop target
    accept_drop(std::nullopt);
}

void HierarchyPanel::delete_entity(const PendingDelete& action)
{
    auto& entities = world().entities;

    if (!entities.is_valid(action.entity))
        return;

    // Protect the exluded entity
    if (action.entity == world().camera)
        return;

    if (!world().document.delete_entity(action.entity, action.mode == DeleteMode::Hierarchy))
        return;

    // Pending destruction already invalidates the entity
    const omega::Entity selected = selected_entity();
    if (selected.is_valid() && !entities.is_valid(selected))
    {
        m_selection.clear();

        m_rename.cancel();
        m_rename_request.reset();
    }
}

void HierarchyPanel::apply_pending_delete()
{
    const auto action = std::exchange(m_pending_delete, std::nullopt);
    if (!action)
        return;

    try
    {
        delete_entity(*action);
    }
    catch (const std::exception& error)
    {
        m_prefab_error = error.what();
    }
}

bool HierarchyPanel::can_create_prefab(omega::Entity root) const
{
    if (m_prefab_mode || !m_authoring.is_open() || !world().entities.is_alive(root))
        return false;

    const auto& hierarchy = world().hierarchy;
    for (auto ancestor = world().camera; ancestor.is_valid(); ancestor = hierarchy.get_parent(ancestor))
    {
        if (ancestor == root)
            return false;
    }
    return true;
}

std::optional<omega::PrefabHandle> HierarchyPanel::create_prefab(omega::Entity root)
{
    if (!can_create_prefab(root))
        return std::nullopt;

    try
    {
        const auto handle =
            capture_prefab(m_authoring, m_engine.prefabs(), root, omega::entity_display_name(root, world().components));
        m_asset_selection.navigate(omega::ErasedHandle::from(handle));
        return handle;
    }
    catch (const std::exception& error)
    {
        m_prefab_error = error.what();
        return std::nullopt;
    }
}

void HierarchyPanel::apply_pending_actions()
{
    try
    {
        if (const auto action = std::exchange(m_pending_reparent, std::nullopt))
            world().document.reparent(world().transforms, action->entity, action->parent);

        if (const auto root = std::exchange(m_pending_prefab_capture, std::nullopt))
            create_prefab(*root);

        if (const auto root = std::exchange(m_pending_prefab_disconnect, std::nullopt))
        {
            auto& components = world().components;
            world().document.record_component_structure("Disconnect Prefab", *root, typeid(omega::PrefabConnection),
                                                        false,
                                                        [&] { components.remove<omega::PrefabConnection>(*root); });
        }

        if (const auto action = std::exchange(m_pending_prefab_instantiation, std::nullopt))
            instantiate_prefab(*action);
    }
    catch (const std::exception& error)
    {
        m_prefab_error = error.what();
    }
}

bool HierarchyPanel::collect_search_matches(omega::Entity entity, omega::HierarchySystem& hierarchy)
{
    if (world().document.is_excluded(entity))
        return false;

    const std::string name = entity_display_name(entity, world().components);

    bool visible = matches_search(name, m_search_query);

    // Every descendant must be evaluated, even if the
    // current entity already matches the search
    for (omega::Entity child : hierarchy.get_children(entity))
    {
        if (collect_search_matches(child, hierarchy))
            visible = true;
    }

    if (visible)
        m_search_visible.insert(entity);

    return visible;
}

void HierarchyPanel::rebuild_search_results(omega::HierarchySystem& hierarchy)
{
    m_search_visible.clear();

    if (m_search_query.empty())
        return;

    for (omega::Entity entity : world().entities)
    {
        if (!hierarchy.has_parent(entity))
            collect_search_matches(entity, hierarchy);
    }
}

bool HierarchyPanel::is_entity_visible(omega::Entity entity) const
{
    if (world().document.is_excluded(entity))
        return false;

    return m_search_query.empty() || m_search_visible.contains(entity);
}

void HierarchyPanel::accept_drop(std::optional<omega::Entity> parent)
{
    if (m_prefab_mode)
        return;
    if (!ImGui::BeginDragDropTarget())
        return;

    const auto* active = ImGui::GetDragDropPayload();

    if (const auto dragged = widgets::dragged_entity(active))
    {
        const auto& entities = world().entities;
        auto& hierarchy = world().hierarchy;
        const bool valid = entities.is_alive(*dragged) && *dragged != world().camera &&
                           (!parent || (entities.is_alive(*parent) && !is_in_subtree(hierarchy, *dragged, *parent)));

        if (valid)
        {
            if (const auto* payload = ImGui::AcceptDragDropPayload(widgets::entity_payload_type);
                payload && payload->IsDelivery())
                m_pending_reparent = PendingReparent{*dragged, parent};
        }
    }

    else if (active && active->IsDataType(widgets::prefab_payload_type))
    {
        const bool valid_parent = !parent || (*parent != world().camera && world().entities.is_alive(*parent));
        if (valid_parent)
        {
            if (const auto prefab = widgets::accept_prefab_payload(m_engine.prefabs()))
                m_pending_prefab_instantiation = PendingPrefabInstantiation{*prefab, parent};
        }
    }

    ImGui::EndDragDropTarget();
}

void HierarchyPanel::instantiate_prefab(const PendingPrefabInstantiation& action)
{
    if (!m_engine.prefabs().is_valid(action.prefab))
        return;

    const auto parent = action.parent.value_or(omega::Entity{});
    if (action.parent && (parent == world().camera || !world().entities.is_alive(parent)))
        return;

    world().document.record_created_entities("Instantiate Prefab", SceneDocument::HistoryIcon::Prefab,
                                             [&]
                                             {
                                                 const auto instance =
                                                     m_engine.prefabs().instantiate(action.prefab, parent, true);
                                                 std::vector<omega::Entity> created;
                                                 created.reserve(instance.entities.size());
                                                 for (const auto& [entity, _] : instance.entities)
                                                     created.push_back(entity);
                                                 if (instance.roots.empty())
                                                     return created;

                                                 m_rename.cancel();
                                                 m_rename_request.reset();
                                                 m_search_query.clear();
                                                 m_selection.set(instance.roots.front());
                                                 m_open_after_drop = action.parent;
                                                 return created;
                                             });
}

} // namespace omega_editor
