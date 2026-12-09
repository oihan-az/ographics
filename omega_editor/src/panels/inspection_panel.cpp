#include <omega_editor/panels/inspection_panel.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/layout/panel_slot.hpp>
#include <omega_editor/layout/property_section.hpp>

#include <omega/engine/engine.hpp>

#include <imgui.h>

#include <algorithm>
#include <unordered_set>

namespace
{

using ComponentType = std::type_index;

const char* component_name(ComponentType type, omega_editor::ComponentEditorRegistry& registry)
{
    for (const auto& editor : registry.editors())
    {
        if (editor.type == type)
            return editor.name.c_str();
    }

    return type.name();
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
            ImGui::BulletText("%s", component_name(provider, registry));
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

        // Draw a concrete component relationship.
        const auto draw_row = [&](ComponentType type, const ImVec4& color, const char* indicator) -> bool
        {
            const auto* related = graph.find(type);

            if (!related || related->alternative)
                return false;

            if (!related->operations.has(entity))
                return false;

            ImGui::PushID(type.name());

            const float row_height = ImGui::GetFrameHeight() + 4.0f;

            ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));

            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));

            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive));

            if (ImGui::Selectable("##RelationshipRow", false, ImGuiSelectableFlags_None, ImVec2(0.0f, row_height)))
            {
                navigation_target = type;
            }

            ImGui::PopStyleColor(3);

            const ImVec2 row_min = ImGui::GetItemRectMin();
            const ImVec2 row_max = ImGui::GetItemRectMax();

            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            const float text_y = row_min.y + (row_max.y - row_min.y - ImGui::GetTextLineHeight()) * 0.5f;

            constexpr float padding = 10.0f;

            const ImVec2 indicator_pos(row_min.x + padding, text_y);

            draw_list->AddText(indicator_pos, ImGui::GetColorU32(color), indicator);

            const float indicator_width = ImGui::CalcTextSize(indicator).x;

            const ImVec2 name_pos(indicator_pos.x + indicator_width + 10.0f, text_y);

            draw_list->AddText(name_pos, ImGui::GetColorU32(ImGuiCol_Text), component_name(type, registry));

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

omega_editor::ComponentEditor* find_component_editor(std::type_index type, omega_editor::ComponentEditorRegistry& registry)
{
    for (omega_editor::ComponentEditor& editor : registry.editors())
    {
        if (editor.type == type)
            return &editor;
    }

    return nullptr;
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
    const bool can_confirm = !adding || components.dependency_graph().unsatisfied_alternatives(editor.type, entity).empty();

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

    ImGui::TextColored(accent, "%s", editor.name.c_str());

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

            ImGui::TextColored(accent, "%s", adding ? "+" : "-");

            ImGui::SameLine(0.0f, 10.0f);

            ImGui::TextUnformatted(component_name(type, registry));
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

InspectionPanel::InspectionPanel(omega::Engine& engine, omega::Entity& selected_entity, ComponentEditorRegistry& registry)
    : m_engine(engine), m_selected_entity(selected_entity), m_registry(registry)
{
}

const char* InspectionPanel::title() const
{
    return "Inspector";
}

void InspectionPanel::render()
{
    {
        omega::ComponentSystem& components = m_engine.components();

        const bool valid_selection = m_selected_entity.is_valid() && m_engine.entities().is_alive(m_selected_entity);

        if (!valid_selection)
        {
            ImGui::TextDisabled("No entity selected");

            // Discard actions associated with a previous selection
            clear_pending_action();
        }
        else
        {
            ImGui::Text("Entity %u", m_selected_entity.index);
            ImGui::Separator();

            // Existing components
            const auto navigation_target = m_navigation_target;
            m_navigation_target.reset();

            for (ComponentEditor& editor : m_registry.editors())
            {
                if (!editor.has(m_selected_entity, components))
                    continue;

                ImGui::PushID(editor.name.c_str());

                const bool navigate = navigation_target == editor.type;

                if (navigate)
                {
                    ImGui::SetScrollFromPosY(ImGui::GetCursorPosY(), 0.2f);
                }

                if (begin_property_section("Component"))
                {
                    bool opened = false;

                    const float button_width = ImGui::GetFrameHeight();

                    if (ImGui::BeginTable("ComponentHeader", 2))
                    {
                        ImGui::TableSetupColumn("Header", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Remove", ImGuiTableColumnFlags_WidthFixed, button_width);

                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);

                        // Expand the target component
                        if (navigate)
                            ImGui::SetNextItemOpen(true, ImGuiCond_Always);

                        opened = ImGui::CollapsingHeader(editor.name.c_str(), ImGuiTreeNodeFlags_DefaultOpen);

                        ImGui::TableSetColumnIndex(1);

                        if (ImGui::Button("X", ImVec2(button_width, button_width)))
                        {
                            m_pending_action = ComponentAction::Remove;
                            m_pending_type = editor.type;
                        }

                        ImGui::EndTable();
                    }

                    if (opened)
                    {
                        ImGui::Spacing();

                        // Draw properties
                        if (m_context)
                            editor.draw(m_selected_entity, components, *m_context);
                        else
                            editor.draw(m_selected_entity, components);

                        // Draw relationships
                        if (auto target = draw_component_relationships(editor, m_selected_entity, components, m_registry))
                        {
                            m_navigation_target = *target;
                        }
                    }
                }
                else if (navigate)
                {
                    // Retry navigation once the target becomes visible.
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
                // Register all available component types before evaluating dependencies
                // Alternative requirements must know their available providers
                for (ComponentEditor& editor : m_registry.editors())
                {
                    if (editor.prepare)
                        editor.prepare(components);
                }

                const auto& graph = components.dependency_graph();

                for (ComponentEditor& editor : m_registry.editors())
                {
                    const auto* node = graph.find(editor.type);
                    if (!node || node->alternative)
                        continue;

                    if (node->operations.has(m_selected_entity))
                        continue;

                    const auto missing = graph.unsatisfied_alternatives(editor.type, m_selected_entity);
                    const bool can_add = missing.empty();

                    ImGui::PushID(editor.name.c_str());

                    if (ImGui::MenuItem(editor.name.c_str(), nullptr, false, can_add))
                    {
                        m_pending_action = ComponentAction::Add;
                        m_pending_type = editor.type;
                    }

                    if (!can_add && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    {
                        ImGui::BeginTooltip();

                        draw_unsatisfied_alternatives(editor.type, m_selected_entity, components, m_registry);

                        ImGui::EndTooltip();
                    }

                    ImGui::PopID();
                }

                ImGui::EndPopup();
            }
        }

        ComponentEditor* editor = m_pending_type.has_value() ? find_component_editor(*m_pending_type, m_registry) : nullptr;

        // Evaluate pending operation
        if (valid_selection && m_pending_action != ComponentAction::None && editor != nullptr && !m_confirmation_open)
        {
            const bool adding = m_pending_action == ComponentAction::Add;

            if (adding && editor->prepare)
                editor->prepare(components);

            const auto& graph = components.dependency_graph();

            if (adding && !graph.unsatisfied_alternatives(editor->type, m_selected_entity).empty())
            {
                clear_pending_action();
            }
            else
            {
                const auto affected = affected_components(editor->type, m_selected_entity, components, adding);

                if (affected.empty())
                {
                    if (adding)
                        editor->create(m_selected_entity, components);
                    else
                        editor->remove(m_selected_entity, components);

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
                draw_component_confirmation(*editor, m_selected_entity, components, m_registry, adding);
            if (result == ConfirmationResult::Confirmed)
            {
                if (adding)
                    editor->create(m_selected_entity, components);
                else
                    editor->remove(m_selected_entity, components);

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

void InspectionPanel::set_context(ComponentEditorContext ctx)
{
    m_context.emplace(std::move(ctx));
}

void InspectionPanel::clear_pending_action()
{
    m_pending_action = ComponentAction::None;
    m_pending_type.reset();
    m_confirmation_open = false;
}

} // namespace omega_editor