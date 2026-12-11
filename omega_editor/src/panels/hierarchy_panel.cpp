#include <omega_editor/icons/icons.hpp>
#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>

#include <omega/core/entity/entity_system.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/engine/engine.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdio>

namespace omega_editor
{

namespace
{

bool entity_exists(omega::Engine& engine, omega::Entity entity)
{
    for (omega::Entity current : engine.entities())
    {
        if (current == entity)
            return true;
    }

    return false;
}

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

icons::DrawIcon resolve_entity_icon(omega::Entity entity, omega::ComponentSystem& components, ComponentEditorRegistry& component_editors)
{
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

} // namespace

HierarchyPanel::HierarchyPanel(omega::Engine& engine, omega::Entity& selected_entity, omega::Entity& excluded_entity,
                               ComponentEditorRegistry& registry)
    : m_engine(engine),
      m_selected_entity(selected_entity), m_excluded_entity(excluded_entity),
      m_registry(registry)
{
}

const char* HierarchyPanel::title() const
{
    return "Hierarchy";
}

void HierarchyPanel::render_toolbar()
{
    const float button_size = ImGui::GetFrameHeight();

    {
        const Fonts::ScopedFont font(Fonts::medium());

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Entities");
    }

    ImGui::SameLine();

    // Align the button to the right edge
    const float available_width = ImGui::GetContentRegionAvail().x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available_width - button_size));

    if (ImGui::Button("##CreateEntity", ImVec2(button_size, button_size)))
    {
        m_engine.entities().create_entity();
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
    omega::HierarchySystem& hierarchy = m_engine.hierarchy();

    render_toolbar();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const ImGuiPayload* payload = ImGui::GetDragDropPayload();

    const bool dragging_entity = payload && payload->IsDataType("ENTITY");

    const float available_height = ImGui::GetContentRegionAvail().y;

    const float footer_height = ImGui::GetFrameHeight() + 12.0f;

    // Determine whether the tree has enough empty space
    // without reserving any additional space for the footer
    const bool has_drop_space = available_height - m_tree_content_height >= footer_height;

    const bool show_footer = dragging_entity && !has_drop_space;

    const float reserved_height = show_footer ? footer_height + ImGui::GetStyle().ItemSpacing.y : 0.0f;

    // Scrollable entity tree
    if (ImGui::BeginChild("##EntityTree", ImVec2(0.0f, -reserved_height), ImGuiChildFlags_None))
    {
        const float horizontal_spacing = ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(horizontal_spacing, 2.0f));

        const float tree_start_y = ImGui::GetCursorPosY();

        bool has_entities = false;

        for (omega::Entity entity : m_engine.entities())
        {
            if (entity == m_excluded_entity)
                continue;

            if (hierarchy.has_parent(entity))
                continue;

            has_entities = true;

            render_entity(entity, hierarchy, 0);
        }

        // Measure only the actual entity tree
        // Include the child's top and bottom padding
        m_tree_content_height = ImGui::GetCursorPosY() - tree_start_y + tree_start_y * 2.0f;

        // Show the root hint inside the tree only when
        // we are not displaying the fixed footer
        render_empty_space(has_entities, dragging_entity && !show_footer);

        ImGui::PopStyleVar();
    }

    ImGui::EndChild();

    // Only display the fixed footer when necessary
    if (show_footer)
        render_empty_space(true, true);

    apply_pending_actions();
}

void HierarchyPanel::render_entity(omega::Entity entity, omega::HierarchySystem& hierarchy, int depth)
{
    if (entity == m_excluded_entity)
        return;

    const auto& children = hierarchy.get_children(entity);

    const bool has_children = std::any_of(children.begin(), children.end(),
                                          [this](omega::Entity child) { return child != m_excluded_entity; });

    ImGui::PushID(static_cast<int>(entity.index));
    ImGui::PushID(static_cast<int>(entity.generation));

    // Expansion state
    ImGuiStorage* storage = ImGui::GetStateStorage();

    const ImGuiID open_id = ImGui::GetID("##Opened");

    bool opened = has_children && storage->GetBool(open_id, false);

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

    const ImVec2 disclosure_min(content_x, row_min.y);

    const ImVec2 disclosure_max(content_x + icon_size + spacing, row_max.y);

    // Full-width interactive row
    const bool was_selected = m_selected_entity == entity;

    const bool pressed =
        ImGui::Selectable("##EntityRow", was_selected, ImGuiSelectableFlags_None, ImVec2(row_width, row_height));

    if (pressed)
    {
        const bool disclosure_clicked = has_children && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                                        ImGui::IsMouseHoveringRect(disclosure_min, disclosure_max);

        if (disclosure_clicked)
        {
            opened = !opened;
            storage->SetBool(open_id, opened);
        }
        else
        {
            m_selected_entity = entity;
        }
    }

    const bool selected = m_selected_entity == entity;

    // Row presentation
    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        draw->PushClipRect(row_min, row_max, true);

        // Selection accent
        if (selected)
        {
            constexpr float accent_width = 3.0f;

            draw->AddRectFilled(ImVec2(row_min.x, row_min.y + 3.0f), ImVec2(row_min.x + accent_width, row_max.y - 3.0f),
                                ImGui::GetColorU32(ImGuiCol_CheckMark), 1.5f);
        }

        float x = content_x;

        // Disclosure arrow
        if (has_children)
        {
            icons::draw_disclosure(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size,
                                   opened, ImGui::GetColorU32(ImGuiCol_TextDisabled));
        }

        // Reserve disclosure space even for leaf entities
        x += icon_size + spacing;

        // Entity icon
        const ImU32 icon_color = ImGui::GetColorU32(selected ? ImGuiCol_Text : ImGuiCol_TextDisabled);

        const icons::DrawIcon icon = resolve_entity_icon(entity, m_engine.components(), m_registry);
        icon(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, icon_color);

        x += icon_size + spacing;

        // Entity name
        {
            const Fonts::ScopedFont font(selected ? Fonts::semibold() : Fonts::medium());

            char name[64];

            std::snprintf(name, sizeof(name), "Entity %u", entity.index);

            const float text_height = ImGui::GetTextLineHeight();

            draw->AddText(ImVec2(x, center_y - text_height * 0.5f), ImGui::GetColorU32(ImGuiCol_Text), name);
        }

        draw->PopClipRect();
    }

    // Drag source
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("ENTITY", &entity, sizeof(omega::Entity));

        {
            const Fonts::ScopedFont font(Fonts::medium());

            const float icon_size = ImGui::GetTextLineHeight();

            ImGui::Dummy(ImVec2(icon_size, icon_size));

            resolve_entity_icon(entity, m_engine.components(), m_registry)(
                ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size, ImGui::GetColorU32(ImGuiCol_Text));

            ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);

            ImGui::Text("Entity %u", entity.index);
        }

        ImGui::EndDragDropSource();
    }

    // Drop target
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY"))
        {
            if (payload->DataSize == static_cast<int>(sizeof(omega::Entity)))
            {
                const auto* dragged_entity = static_cast<const omega::Entity*>(payload->Data);

                if (*dragged_entity != entity)
                {
                    m_pending_reparent = PendingReparent{*dragged_entity, entity};
                }
            }
        }

        ImGui::EndDragDropTarget();
    }

    // Context menu
    if (ImGui::BeginPopupContextItem("EntityContextMenu"))
    {
        m_selected_entity = entity;

        if (ImGui::MenuItem("Delete"))
            m_pending_delete = entity;

        ImGui::EndPopup();
    }

    ImGui::PopID();
    ImGui::PopID();

    // Render children at the next indentation level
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
        m_selected_entity = omega::Entity{};

    const ImGuiPayload* active_payload = ImGui::GetDragDropPayload();

    const bool dragging_entity = active_payload && active_payload->IsDataType("ENTITY");

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    // Contextual empty-space presentation
    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        const char* message = nullptr;

        if (dragging_entity && show_root_hint)
        {
            message = "Drop here to move to root";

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
            message = "No entities to display";
        }

        if (message)
        {
            const Fonts::ScopedFont font(Fonts::medium());

            const ImVec2 text_size = ImGui::CalcTextSize(message);

            const ImVec2 text_position((min.x + max.x - text_size.x) * 0.5f, (min.y + max.y - text_size.y) * 0.5f);

            draw->PushClipRect(min, max, true);

            draw->AddText(text_position, ImGui::GetColorU32(ImGuiCol_TextDisabled), message);

            draw->PopClipRect();
        }
    }

    // Root drop target
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY"))
        {
            if (payload->DataSize == static_cast<int>(sizeof(omega::Entity)))
            {
                const auto* dragged_entity = static_cast<const omega::Entity*>(payload->Data);

                m_pending_reparent = PendingReparent{*dragged_entity, std::nullopt};
            }
        }

        ImGui::EndDragDropTarget();
    }
}

void HierarchyPanel::apply_pending_actions()
{
    omega::HierarchySystem& hierarchy = m_engine.hierarchy();

    // Reparent entity
    if (m_pending_reparent)
    {
        const PendingReparent action = *m_pending_reparent;

        m_pending_reparent.reset();

        if (entity_exists(m_engine, action.entity))
        {
            if (action.parent)
            {
                const omega::Entity parent = *action.parent;

                const bool valid_parent =
                    entity_exists(m_engine, parent) && !is_in_subtree(hierarchy, action.entity, parent);

                if (valid_parent)
                {
                    hierarchy.set_parent(action.entity, parent);
                }
            }
            else
            {
                if (hierarchy.has_parent(action.entity))
                    hierarchy.clear_parent(action.entity);
            }
        }
    }

    // Delete entity
    if (m_pending_delete)
    {
        const omega::Entity entity = *m_pending_delete;

        m_pending_delete.reset();

        if (entity_exists(m_engine, entity))
        {
            m_engine.entities().destroy_entity(entity);

            // Clear selection if it was invalidated by deletion
            if (!entity_exists(m_engine, m_selected_entity))
                m_selected_entity = omega::Entity{};
        }
    }
}

} // namespace omega_editor