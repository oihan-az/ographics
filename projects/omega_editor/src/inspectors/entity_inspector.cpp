#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_editor/component_editor/editors/transform_editor.hpp>
#include <omega_editor/component_editor/editors/orthogonal_camera_editor.hpp>
#include <omega_editor/component_editor/editors/perspective_camera_editor.hpp>
#include <omega_editor/inspectors/inspector_registry.hpp>
#include <omega_editor/inspectors/scoped_inspector_id.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <omega_scene/name/entity_name.hpp>

#include <omega_ecs/entity/entity_system.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <unordered_set>

namespace
{

template <typename TCamera>
void edit_camera_with_history(omega::Entity entity, omega::ComponentSystem& components,
                              omega_editor::SceneDocument& document, const char* label, bool (*draw)(TCamera&))
{
    if (const auto* camera = components.get<TCamera>(entity))
    {
        auto after = *camera;
        if (!draw(after))
            return;

        document.record_entity_edit(
            label, entity,
            [&components, before = *camera, after](omega::Entity target, bool forward)
            {
                auto* value = components.get<TCamera>(target);
                if (!value || !components.has_requested<TCamera>(target))
                    return false;

                // Projection changes are authoring data; preserve any derived camera state
                value->proj = forward ? after.proj : before.proj;
                components.mark_dirty<TCamera>(target);
                return true;
            },
            omega_editor::SceneDocument::HistoryIcon::Camera, false, ImGui::GetActiveID());
    }
}

using ComponentType = std::type_index;

omega_editor::ComponentEditor* find_component_editor(std::type_index type,
                                                     omega_editor::ComponentEditorRegistry& registry)
{
    for (omega_editor::ComponentEditor& editor : registry.editors())
    {
        if (editor.type == type)
            return &editor;
    }

    return nullptr;
}

struct ComponentPresentation
{
    const char* name;
    omega_editor::icons::DrawIcon icon;
};

ComponentPresentation component_presentation(ComponentType type, omega_editor::ComponentEditorRegistry& registry)
{
    if (const auto* editor = find_component_editor(type, registry))
    {
        return {editor->name.c_str(), editor->icon ? editor->icon : omega_editor::icons::draw_default_component};
    }

    return {type.name(), omega_editor::icons::draw_default_component};
}

bool component_menu_item(const ComponentPresentation& component, float width, bool enabled)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    const float icon_size = ImGui::GetTextLineHeight() + 2.0f;
    const float row_height = ImGui::GetFrameHeight() + 2.0f;

    const float padding = style.FramePadding.x;
    const float spacing = style.ItemInnerSpacing.x;

    ImGui::BeginDisabled(!enabled);

    const bool pressed =
        ImGui::Selectable("##ComponentMenuItem", false, ImGuiSelectableFlags_None, ImVec2(width, row_height));

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        const float center_y = (min.y + max.y) * 0.5f;

        const ImU32 icon_color = ImGui::GetColorU32(enabled ? ImGuiCol_TextDisabled : ImGuiCol_Text);

        const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_Text);

        float x = min.x + padding;

        draw_list->PushClipRect(min, max, true);

        // Component icon
        component.icon(draw_list, ImVec2(x, center_y - icon_size * 0.5f), icon_size, icon_color);

        x += icon_size + spacing;

        // Component name
        draw_list->AddText(ImVec2(x, center_y - ImGui::GetTextLineHeight() * 0.5f), text_color, component.name);

        // Missing dependency indicator
        if (!enabled)
        {
            const ImVec2 warning_position(max.x - padding - icon_size, center_y - icon_size * 0.5f);
            constexpr ImU32 warning_color = IM_COL32(216, 175, 104, 255);
            omega_editor::icons::draw_warning(draw_list, warning_position, icon_size, warning_color);
        }

        draw_list->PopClipRect();
    }

    ImGui::EndDisabled();

    return pressed;
}

void draw_component_label(const ComponentPresentation& component)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    const float icon_size = ImGui::GetTextLineHeight();

    // Reserve layout space for the icon
    ImGui::Dummy(ImVec2(icon_size, icon_size));

    if (ImGui::IsItemVisible())
    {
        component.icon(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size,
                       ImGui::GetColorU32(ImGuiCol_TextDisabled));
    }

    ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);

    ImGui::TextUnformatted(component.name);
}

std::vector<ComponentType> affected_components(ComponentType type, omega::Entity entity,
                                               omega::ComponentSystem& components, bool adding)
{
    std::vector<ComponentType> result;

    const auto& graph = components.dependency_graph();
    const auto order = adding ? graph.dependency_order(type) : graph.removal_order(type, entity);
    for (const auto& current : order)
    {
        if (current == type)
            continue;

        const auto* node = graph.find(current);
        if (!node || node->alternative)
            continue;

        const bool exists = node->operations.has(entity);

        if (adding && !exists)
            result.push_back(current);

        if (!adding && exists)
            result.push_back(current);
    }

    return result;
}

void draw_unsatisfied_alternatives(ComponentType type, omega::Entity entity, omega::ComponentSystem& components,
                                   omega_editor::ComponentEditorRegistry& registry)
{
    const auto& graph = components.dependency_graph();
    const auto missing = graph.unsatisfied_alternatives(type, entity);
    if (missing.empty())
        return;

    ImGui::TextUnformatted("Missing component dependencies");

    for (ComponentType requirement : missing)
    {
        const auto* node = graph.find(requirement);

        if (!node)
            continue;

        ImGui::Spacing();
        ImGui::TextDisabled("Requires at least one of:");

        if (node->dependencies.empty())
        {
            ImGui::BulletText("No compatible component types registered");
            continue;
        }

        for (ComponentType provider : node->dependencies)
        {
            draw_component_label(component_presentation(provider, registry));
        }
    }
}

std::optional<ComponentType> draw_component_relationships(const omega_editor::ComponentEditor& editor,
                                                          omega::Entity entity, omega::ComponentSystem& components,
                                                          omega_editor::ComponentEditorRegistry& registry)
{
    const auto& graph = components.dependency_graph();
    const auto* node = graph.find(editor.type);

    if (!node)
        return std::nullopt;

    std::optional<ComponentType> navigation_target;

    ImGui::PushID("Relationships");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::TreeNodeEx("Relationships"))
    {
        ImGui::Spacing();

        const ImVec4 dependency_color(0.40f, 0.65f, 0.95f, 1.0f);
        const ImVec4 dependant_color(0.75f, 0.55f, 0.95f, 1.0f);

        // Draw a concrete component relationship
        const auto draw_row = [&](ComponentType type, const ImVec4& color, const char* indicator) -> bool
        {
            const auto* related = graph.find(type);

            if (!related || related->alternative)
                return false;

            if (!related->operations.has(entity))
                return false;

            const auto presentation = component_presentation(type, registry);

            ImGui::PushID(type.name());

            const ImGuiStyle& style = ImGui::GetStyle();

            const float row_height = ImGui::GetFrameHeight() + 4.0f;

            ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));

            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));

            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive));

            if (ImGui::Selectable("##RelationshipRow", false, ImGuiSelectableFlags_None, ImVec2(0.0f, row_height)))
            {
                navigation_target = type;
            }

            ImGui::PopStyleColor(3);

            if (ImGui::IsItemVisible())
            {
                const ImVec2 row_min = ImGui::GetItemRectMin();
                const ImVec2 row_max = ImGui::GetItemRectMax();

                ImDrawList* draw_list = ImGui::GetWindowDrawList();

                const float center_y = (row_min.y + row_max.y) * 0.5f;

                const float text_height = ImGui::GetTextLineHeight();
                const float text_y = center_y - text_height * 0.5f;

                const float icon_size = text_height + 2.0f;
                const float padding = style.FramePadding.x;
                const float spacing = style.ItemInnerSpacing.x;

                const float indicator_width = std::max(ImGui::CalcTextSize(">").x, ImGui::CalcTextSize("<").x);

                float x = row_min.x + padding;

                draw_list->PushClipRect(row_min, row_max, true);

                // Relationship indicator
                draw_list->AddText(ImVec2(x, text_y), ImGui::GetColorU32(color), indicator);

                x += indicator_width + spacing;

                // Component icon
                presentation.icon(draw_list, ImVec2(x, center_y - icon_size * 0.5f), icon_size,
                                  ImGui::GetColorU32(ImGuiCol_TextDisabled));

                x += icon_size + spacing;

                // Component name
                draw_list->AddText(ImVec2(x, text_y), ImGui::GetColorU32(ImGuiCol_Text), presentation.name);

                draw_list->PopClipRect();
            }

            ImGui::Spacing();
            ImGui::PopID();

            return true;
        };

        // Dependencies
        ImGui::PushID("Dependencies");

        ImGui::TextDisabled("Dependencies");
        ImGui::Spacing();

        bool found_dependency = false;

        for (ComponentType type : node->dependencies)
        {
            const auto* dependency = graph.find(type);

            if (!dependency)
                continue;

            if (!dependency->alternative)
            {
                found_dependency |= draw_row(type, dependency_color, ">");
                continue;
            }

            // Alternative dependency group
            found_dependency = true;

            ImGui::PushID(type.name());

            ImGui::TextDisabled("Any of");
            ImGui::Indent(10.0f);

            bool found_provider = false;

            for (ComponentType provider : dependency->dependencies)
            {
                found_provider |= draw_row(provider, dependency_color, ">");
            }

            if (!found_provider)
            {
                ImGui::TextColored(ImVec4(0.90f, 0.35f, 0.35f, 1.0f), "No compatible component");
            }

            ImGui::Unindent(10.0f);
            ImGui::PopID();
        }

        if (!found_dependency)
            ImGui::TextDisabled("  None");

        ImGui::PopID();

        ImGui::Spacing();

        // Dependants
        ImGui::PushID("Dependants");

        ImGui::TextDisabled("Dependants");
        ImGui::Spacing();

        bool found_dependant = false;

        std::unordered_set<ComponentType> displayed_dependants;

        const auto draw_dependant = [&](ComponentType type)
        {
            if (!displayed_dependants.insert(type).second)
                return;

            found_dependant |= draw_row(type, dependant_color, "<");
        };

        for (ComponentType type : node->dependants)
        {
            const auto* dependant = graph.find(type);

            if (!dependant)
                continue;

            if (!dependant->alternative)
            {
                draw_dependant(type);
                continue;
            }

            // Traverse the alternative group to reach
            // the actual dependant components
            for (ComponentType concrete : dependant->dependants)
            {
                draw_dependant(concrete);
            }
        }

        if (!found_dependant)
            ImGui::TextDisabled("  None");

        ImGui::PopID();

        ImGui::TreePop();
    }

    ImGui::PopID();

    return navigation_target;
}

enum class ConfirmationResult
{
    None,
    Confirmed,
    Cancelled
};

ConfirmationResult draw_component_confirmation(const omega_editor::ComponentEditor& editor, omega::Entity entity,
                                               omega::ComponentSystem& components,
                                               omega_editor::ComponentEditorRegistry& registry, bool adding)
{
    constexpr float popup_width = 420.0f;

    ImGui::SetNextWindowSize(ImVec2(popup_width, 0.0f), ImGuiCond_Appearing);

    if (!ImGui::BeginPopupModal("Confirm component change", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return ConfirmationResult::None;
    }

    const auto affected = affected_components(editor.type, entity, components, adding);
    const bool can_confirm =
        !adding || components.dependency_graph().unsatisfied_alternatives(editor.type, entity).empty();

    if (!can_confirm)
    {
        ImGui::Spacing();

        draw_unsatisfied_alternatives(editor.type, entity, components, registry);
    }

    const ImVec4 accent = adding ? ImVec4(0.30f, 0.75f, 0.50f, 1.0f) : ImVec4(0.90f, 0.35f, 0.35f, 1.0f);

    ConfirmationResult result = ConfirmationResult::None;

    // Header
    ImGui::TextColored(accent, "%s", adding ? "Add component" : "Remove component");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Description
    ImGui::TextDisabled("%s", adding ? "Adding" : "Removing");

    ImGui::SameLine(0.0f, 5.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, accent);

    draw_component_label(component_presentation(editor.type, registry));

    ImGui::PopStyleColor();

    ImGui::Spacing();

    ImGui::TextDisabled("%s", adding ? "requires the following additional components:"
                                     : "will also remove the following components:");

    ImGui::Spacing();

    // Affected components
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));

    const float row_height = ImGui::GetTextLineHeightWithSpacing() + 8.0f;

    const float list_height = std::min(row_height * static_cast<float>(affected.size()) + 12.0f, 220.0f);

    if (ImGui::BeginChild("AffectedComponents", ImVec2(0.0f, list_height), ImGuiChildFlags_Borders))
    {
        for (const auto& type : affected)
        {
            ImGui::Spacing();

            // Operation indicator
            ImGui::TextColored(accent, "%s", adding ? "+" : "-");

            ImGui::SameLine(0.0f, 10.0f);

            // Component icon and name
            draw_component_label(component_presentation(type, registry));
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::Spacing();

    ImGui::TextDisabled("%s", adding ? "Missing dependencies will be created automatically."
                                     : "These components will be removed from this entity.");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Footer
    const char* confirm_label = adding ? "Add components" : "Remove components";

    const ImGuiStyle& style = ImGui::GetStyle();

    const float cancel_width = ImGui::CalcTextSize("Cancel").x + style.FramePadding.x * 2.0f;

    const float confirm_width = ImGui::CalcTextSize(confirm_label).x + style.FramePadding.x * 2.0f;

    const float total_width = cancel_width + confirm_width + style.ItemSpacing.x;

    const float available_width = ImGui::GetContentRegionAvail().x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available_width - total_width));

    if (ImGui::Button("Cancel"))
    {
        result = ConfirmationResult::Cancelled;
        ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(accent.x * 0.65f, accent.y * 0.65f, accent.z * 0.65f, 1.0f));

    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);

    ImGui::PushStyleColor(ImGuiCol_ButtonActive, accent);

    ImGui::BeginDisabled(!can_confirm);

    if (ImGui::Button(confirm_label))
    {
        result = ConfirmationResult::Confirmed;
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndDisabled();

    ImGui::PopStyleColor(3);

    ImGui::EndPopup();

    return result;
}

} // namespace

namespace omega_editor
{

EntityInspector::EntityInspector(omega::EntitySystem& entities, omega::ComponentSystem& components,
                                 SceneDocument& document, ComponentEditorRegistry& registry)
    : m_entities(&entities), m_components(&components), m_document(&document), m_registry(registry)
{
}

void EntityInspector::set_world(omega::EntitySystem& entities, omega::ComponentSystem& components,
                                SceneDocument& document)
{
    m_entities = &entities;
    m_components = &components;
    m_document = &document;
    reset();
}

void EntityInspector::render(omega::Entity entity)
{
    if (m_close_popups)
        dismiss_popups();

    if (!m_edit_error.empty())
    {
        ImGui::TextWrapped("%s", m_edit_error.c_str());
        if (ImGui::SmallButton("Dismiss##SceneEditError"))
            m_edit_error.clear();
    }

    {
        omega::ComponentSystem& components = *m_components;

        const bool valid_selection = entity.is_valid() && m_entities->is_alive(entity);

        if (!valid_selection || !m_rename.active(entity))
            m_rename.cancel();

        if (!valid_selection)
        {
            ImGui::TextDisabled("No entity selected");

            // Discard actions associated with a previous selection
            clear_pending_action();
        }
        else
        {
            ImGui::PushID(static_cast<int>(entity.index));
            ImGui::PushID(static_cast<int>(entity.generation));

            if (m_rename.active(entity))
            {
                m_rename.render(-1.0f, [this](omega::Entity target, const std::string& name)
                                { return m_document->rename(target, name); });
            }
            else
            {
                const fonts::ScopedFont font(fonts::semibold());

                const std::string name = entity_display_name(entity, components);

                const float height = ImGui::GetFrameHeight();

                const bool clicked = ImGui::Button("##EntityName", ImVec2(-1.0f, height));

                if (ImGui::IsItemVisible())
                {
                    const ImGuiStyle& style = ImGui::GetStyle();

                    const ImVec2 min = ImGui::GetItemRectMin();
                    const ImVec2 max = ImGui::GetItemRectMax();

                    ImDrawList* draw = ImGui::GetWindowDrawList();

                    const float text_height = ImGui::GetTextLineHeight();

                    const float center_y = (min.y + max.y) * 0.5f;

                    const float text_y = center_y - text_height * 0.5f;

                    const float padding = style.FramePadding.x;
                    const float spacing = style.ItemInnerSpacing.x;

                    // Rename icon layout
                    const float icon_size = text_height;

                    const ImVec2 icon_position(max.x - padding - icon_size, center_y - icon_size * 0.5f);

                    // Entity name - reserve space for the icon
                    draw->PushClipRect(min, ImVec2(std::max(min.x, icon_position.x - spacing), max.y), true);

                    draw->AddText(ImVec2(min.x + padding, text_y), ImGui::GetColorU32(ImGuiCol_Text), name.c_str());

                    draw->PopClipRect();

                    // Rename icon
                    draw->PushClipRect(min, max, true);

                    icons::draw_rename(
                        draw, icon_position, icon_size,
                        ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled));

                    draw->PopClipRect();
                }

                ImGui::SetItemTooltip("Rename entity");

                if (clicked)
                    m_rename.begin(entity, components);
            }

            ImGui::PopID();
            ImGui::PopID();

            ImGui::TextDisabled("Entity %u | Generation %u", entity.index, entity.generation);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Existing components
            const auto navigation_target = m_navigation_target;
            m_navigation_target.reset();

            for (ComponentEditor& editor : m_registry.editors())
            {
                if (!editor.has(entity, components))
                    continue;

                ImGui::PushID(editor.type.name());

                const bool navigate = navigation_target == editor.type;

                if (navigate)
                {
                    ImGui::SetScrollFromPosY(ImGui::GetCursorPosY(), 0.2f);
                }

                if (begin_property_section("Component"))
                {
                    const auto header = widgets::component_header(editor.name.c_str(), editor.icon, navigate);

                    // Request component removal
                    if (header.remove_requested)
                    {
                        m_pending_action = ComponentAction::Remove;
                        m_pending_type = editor.type;
                    }

                    if (header.opened)
                    {
                        ImGui::Spacing();

                        // Draw properties
                        if (editor.type == typeid(omega::Transform))
                        {
                            if (const auto* transform = components.get<omega::Transform>(entity))
                            {
                                auto draft = *transform;
                                bool active = false;
                                edit_transform(draft, &active);
                                m_document->preview_transform(entity, draft, SceneDocument::TransformSource::Inspector,
                                                              active);
                            }
                        }
                        else if (editor.type == typeid(omega::PerspectiveCamera))
                        {
                            edit_camera_with_history<omega::PerspectiveCamera>(
                                entity, components, *m_document, "Edit Perspective Camera", edit_perspective_camera);
                        }
                        else if (editor.type == typeid(omega::OrthogonalCamera))
                        {
                            edit_camera_with_history<omega::OrthogonalCamera>(
                                entity, components, *m_document, "Edit Orthographic Camera", edit_orthogonal_camera);
                        }
                        else
                        {
                            ComponentPropertyReplay replay;
                            const bool changed = m_context ? editor.draw(entity, components, *m_context, &replay)
                                                           : editor.draw(entity, components, &replay);
                            if (changed &&
                                (!replay ||
                                 !m_document->record_entity_edit(
                                     "Edit " + editor.name, entity,
                                     [&components, replay = std::move(replay)](omega::Entity target, bool forward)
                                     { return replay(components, target, forward); },
                                     SceneDocument::HistoryIcon::Component, true, ImGui::GetActiveID(), editor.type)))
                            {
                                m_document->note_untracked_edit();
                            }
                        }

                        // Draw relationships
                        if (auto target = draw_component_relationships(editor, entity, components, m_registry))
                        {
                            m_navigation_target = *target;
                        }
                    }
                }
                else if (navigate)
                {
                    // Retry navigation once the target becomes visible
                    m_navigation_target = editor.type;
                }

                end_property_section();

                ImGui::PopID();
            }

            // Add component
            ImGui::Separator();

            if (ImGui::Button("Add Component", ImVec2(-1.0f, 0.0f)))
            {
                ImGui::OpenPopup("AddComponentPopup");
            }

            if (ImGui::BeginPopup("AddComponentPopup"))
            {
                // Register all available component types before
                // evaluating dependencies
                for (ComponentEditor& editor : m_registry.editors())
                {
                    if (editor.prepare)
                        editor.prepare(components);
                }

                const auto& graph = components.dependency_graph();

                const ImGuiStyle& style = ImGui::GetStyle();

                const float icon_size = ImGui::GetTextLineHeight() + 2.0f;

                // Calculate a common width for all menu items
                float max_name_width = 0.0f;

                for (const ComponentEditor& editor : m_registry.editors())
                {
                    max_name_width = std::max(max_name_width, ImGui::CalcTextSize(editor.name.c_str()).x);
                }

                const float row_width =
                    style.FramePadding.x * 2.0f + icon_size * 2.0f + style.ItemInnerSpacing.x * 2.0f + max_name_width;

                // Draw available components
                for (ComponentEditor& editor : m_registry.editors())
                {
                    const auto* node = graph.find(editor.type);

                    if (!node || node->alternative)
                        continue;

                    if (node->operations.has(entity))
                        continue;

                    const auto missing = graph.unsatisfied_alternatives(editor.type, entity);

                    const bool can_add = missing.empty();

                    const auto presentation = component_presentation(editor.type, m_registry);

                    ImGui::PushID(editor.type.name());

                    if (component_menu_item(presentation, row_width, can_add))
                    {
                        m_pending_action = ComponentAction::Add;
                        m_pending_type = editor.type;
                    }

                    if (!can_add && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    {
                        ImGui::BeginTooltip();

                        draw_unsatisfied_alternatives(editor.type, entity, components, m_registry);

                        ImGui::EndTooltip();
                    }

                    ImGui::PopID();
                }

                ImGui::EndPopup();
            }
        }

        ComponentEditor* editor =
            m_pending_type.has_value() ? find_component_editor(*m_pending_type, m_registry) : nullptr;

        // Evaluate pending operation
        if (valid_selection && m_pending_action != ComponentAction::None && editor != nullptr && !m_confirmation_open)
        {
            const bool adding = m_pending_action == ComponentAction::Add;

            if (adding && editor->prepare)
                editor->prepare(components);

            const auto& graph = components.dependency_graph();

            if (adding && !graph.unsatisfied_alternatives(editor->type, entity).empty())
            {
                clear_pending_action();
            }
            else
            {
                const auto affected = affected_components(editor->type, entity, components, adding);

                if (affected.empty())
                {
                    apply_component_action(entity, adding, editor->type, editor->name,
                                           [&]
                                           {
                                               if (adding)
                                                   editor->create(entity, components);
                                               else
                                                   editor->remove(entity, components);
                                           });

                    clear_pending_action();
                }
                else
                {
                    ImGui::OpenPopup("Confirm component change");
                    m_confirmation_open = true;
                }
            }
        }

        // Confirmation popup
        editor = m_pending_type.has_value() ? find_component_editor(*m_pending_type, m_registry) : nullptr;
        if (valid_selection && editor != nullptr && m_pending_action != ComponentAction::None && m_confirmation_open)
        {
            const bool adding = m_pending_action == ComponentAction::Add;

            const ConfirmationResult result =
                draw_component_confirmation(*editor, entity, components, m_registry, adding);
            if (result == ConfirmationResult::Confirmed)
            {
                apply_component_action(entity, adding, editor->type, editor->name,
                                       [&]
                                       {
                                           if (adding)
                                               editor->create(entity, components);
                                           else
                                               editor->remove(entity, components);
                                       });

                clear_pending_action();
            }
            else if (result == ConfirmationResult::Cancelled)
            {
                clear_pending_action();
            }
        }

        if (m_confirmation_open && !ImGui::IsPopupOpen("Confirm component change"))
            clear_pending_action();
    }
}

void EntityInspector::apply_component_action(omega::Entity entity, bool adding, std::type_index type,
                                             const std::string& component, const std::function<void()>& action)
{
    try
    {
        m_document->record_component_structure(std::string(adding ? "Add " : "Remove ") + component, entity, type,
                                               adding, action);
    }
    catch (const std::exception& error)
    {
        m_edit_error = error.what();
    }
}

void EntityInspector::set_context(ComponentEditorContext ctx)
{
    m_context.emplace(std::move(ctx));
}

void EntityInspector::reset()
{
    m_edit_error.clear();
    m_rename.cancel();
    m_navigation_target.reset();

    clear_pending_action();
    m_close_popups = true;
}

void EntityInspector::reset_ui()
{
    reset();
    dismiss_popups();
}

void EntityInspector::dismiss_popups()
{
    m_close_popups = false;

    if (ImGui::IsPopupOpen("Confirm component change"))
    {
        if (ImGui::BeginPopupModal("Confirm component change", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }

    if (ImGui::IsPopupOpen("AddComponentPopup"))
    {
        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }
}

void EntityInspector::clear_pending_action()
{
    m_pending_action = ComponentAction::None;
    m_pending_type.reset();
    m_confirmation_open = false;
}

void register_entity_inspector(InspectorRegistry& registry, EntityInspector& inspector)
{
    registry.register_inspector<omega::Entity>("EntityInspector", {.matches = {},
                                                                   .render =
                                                                       [&inspector](omega::Entity entity)
                                                                   {
                                                                       const ScopedInspectorId scope("EntityInspector");
                                                                       inspector.render(entity);
                                                                       return true;
                                                                   },
                                                                   .reset =
                                                                       [&inspector]
                                                                   {
                                                                       // Popup identifiers must use the same scope as rendering
                                                                       const ScopedInspectorId scope("EntityInspector");
                                                                       inspector.reset_ui();
                                                                   }});
}

} // namespace omega_editor
