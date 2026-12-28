#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/layout/viewport_icons.hpp>
#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/layout/viewport_toolbar.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/gizmos/transform_gizmo.hpp>
#include <omega_editor/widgets/bar_separator.hpp>
#include <omega_editor/widgets/icon_menu.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/layout/viewport_overlay_settings.hpp>
#include <omega_editor/rendering/selection_highlight_settings.hpp>
#include <omega_editor/layout/viewport_snap_settings.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_graphics/pipelines/scene_pipeline_registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <string>
#include <limits>

namespace
{

void center_vertically(float item_height)
{
    ImGui::SetCursorPosY((ImGui::GetWindowHeight() - item_height) * 0.5f);
}

constexpr float picker_padding_x = 8.0f;
constexpr float picker_chevron_width = 12.0f;
constexpr float picker_spacing = 5.0f;

float flat_picker_width(const char* label)
{
    return ImGui::CalcTextSize(label).x + picker_padding_x * 2.0f + picker_spacing + picker_chevron_width;
}

const char* scene_pipeline_label(const omega::ScenePipelineRegistry& pipelines, std::string_view active_pipeline)
{
    const auto& entries = pipelines.entries();
    const auto active = std::find_if(entries.begin(), entries.end(),
                                     [active_pipeline](const auto& entry) { return entry.id == active_pipeline; });
    return active == entries.end() ? "Pipeline" : active->name.c_str();
}

bool flat_picker_button(const char* id, const char* label)
{
    constexpr float padding_x = picker_padding_x;
    constexpr float chevron_width = picker_chevron_width;
    constexpr float height = 24.0f;

    const ImVec2 text_size = ImGui::CalcTextSize(label);

    const ImVec2 size{flat_picker_width(label), height};

    ImGui::InvisibleButton(id, size);

    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    ImDrawList* draw = ImGui::GetWindowDrawList();

    if (hovered)
    {
        draw->AddRectFilled(min, max, IM_COL32(255, 255, 255, 16), 4.0f);
    }

    draw->AddText(ImVec2(min.x + padding_x, min.y + (height - text_size.y) * 0.5f),
                  hovered ? IM_COL32(230, 235, 245, 255) : IM_COL32(170, 180, 195, 255), label);

    omega_editor::icons::draw_chevron(draw, ImVec2(max.x - padding_x - chevron_width * 0.5f, min.y + height * 0.5f),
                                      true, IM_COL32(135, 145, 160, 220));

    return clicked;
}

using IconDrawFunction = void (*)(ImDrawList*, ImVec2, float, ImU32);

bool operation_button(const char* id, const char* tooltip, bool selected, IconDrawFunction draw_icon)
{
    constexpr float button_size = 24.0f;
    constexpr float icon_size = 16.0f;

    center_vertically(button_size);

    const ImVec2 position = ImGui::GetCursorScreenPos();

    const bool clicked = ImGui::InvisibleButton(id, ImVec2(button_size, button_size));

    const bool hovered = ImGui::IsItemHovered();

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    if (selected || hovered)
    {
        const ImU32 background =
            selected ? ImGui::GetColorU32(ImGuiCol_HeaderActive, 0.70f) : ImGui::GetColorU32(ImGuiCol_ButtonHovered);

        draw_list->AddRectFilled(position, ImVec2(position.x + button_size, position.y + button_size), background,
                                 4.0f);
    }

    const ImU32 color = ImGui::GetColorU32(selected  ? ImGuiCol_CheckMark
                                           : hovered ? ImGuiCol_Text
                                                     : ImGuiCol_TextDisabled);

    const ImVec2 icon_position{position.x + (button_size - icon_size) * 0.5f,
                               position.y + (button_size - icon_size) * 0.5f};

    draw_icon(draw_list, icon_position, icon_size, color);

    if (hovered)
        ImGui::SetTooltip("%s", tooltip);

    return clicked;
}

bool toolbar_icon_button(const char* id, const char* tooltip, ImVec2 size,
                         const std::function<void(ImDrawList*, ImVec2, ImU32)>& draw_icon)
{
    const ImVec2 position = ImGui::GetCursorScreenPos();

    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    ImDrawList* draw = ImGui::GetWindowDrawList();

    if (hovered || held)
    {
        const ImU32 background = ImGui::GetColorU32(held ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered);

        draw->AddRectFilled(position, {position.x + size.x, position.y + size.y}, background, 4.0f);
    }

    const ImU32 color = ImGui::GetColorU32(hovered || held ? ImGuiCol_Text : ImGuiCol_TextDisabled);

    const ImVec2 center{position.x + size.x * 0.5f, position.y + size.y * 0.5f};

    draw_icon(draw, center, color);

    if (hovered && tooltip)
        ImGui::SetTooltip("%s", tooltip);

    return clicked;
}

} // namespace

namespace omega_editor
{

namespace
{

void draw_debug_picker(DebugVisualizationRegistry& registry)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Debug Visualizations");
    ImGui::BeginDisabled(registry.active_id().empty());
    if (widgets::reset_button_right("##ResetDebug", "Return to normal rendering"))
        registry.select({});
    ImGui::EndDisabled();
    ImGui::Separator();

    const auto& entries = registry.entries();
    const float indent = ImGui::GetTreeNodeToLabelSpacing();
    for (const auto& group : registry.groups())
    {
        ImGui::PushID(group.id.c_str());
        const auto first = entries.begin() + group.first;
        const auto last = first + group.count;
        const bool active =
            std::any_of(first, last, [&](const auto& entry) { return registry.active_id() == entry.id; });

        if (active)
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
        constexpr auto flags =
            ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        const bool open = ImGui::TreeNodeEx("##Group", flags, "%s", group.name.c_str());
        if (active)
            ImGui::PopStyleColor();
        if (open)
        {
            ImGui::Indent(indent);
            for (auto it = first; it != last; ++it)
            {
                ImGui::PushID(it->id.c_str());
                const bool selected = registry.active_id() == it->id;
                if (ImGui::Selectable(it->name.c_str(), selected, ImGuiSelectableFlags_NoAutoClosePopups))
                    registry.select(selected ? std::string_view{} : std::string_view(it->id));
                if (selected)
                {
                    const auto min = ImGui::GetItemRectMin();
                    const auto max = ImGui::GetItemRectMax();
                    const float radius = ImGui::GetFontSize() * 0.18f;
                    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(max.x - 3.0f * radius, (min.y + max.y) * 0.5f),
                                                                radius, ImGui::GetColorU32(ImGuiCol_CheckMark));
                }
                ImGui::PopID();
            }
            ImGui::Unindent(indent);
        }
        ImGui::PopID();
    }

    if (const auto* selected = registry.active(); selected && selected->draw_settings)
    {
        ImGui::Spacing();
        ImGui::SeparatorText(selected->name.c_str());
        ImGui::PushID(selected->id.c_str());
        selected->draw_settings();
        ImGui::PopID();
    }
}

} // namespace

ViewportToolbar::ViewportToolbar(omega::ComponentSystem& components, const omega::Entity& editor_camera)
    : m_components(&components), m_editor_camera(editor_camera)
{
}

float ViewportToolbar::height() const
{
    return ImGui::GetFrameHeight();
}

void ViewportToolbar::set_world(omega::ComponentSystem& components, omega::Entity editor_camera)
{
    m_components = &components;
    m_editor_camera = editor_camera;
}

ViewportToolbarAction ViewportToolbar::render(const ViewportRect& available, CameraViewport& viewport,
                                              TransformGizmo& gizmo, SelectionHighlightSettings& highlights,
                                              const omega::ScenePipelineRegistry& pipelines,
                                              std::string_view active_pipeline,
                                              std::optional<std::string>& requested_pipeline,
                                              DebugVisualizationRegistry* visualizations, bool allow_pipeline_selection)
{
    const float toolbar_height = height();

    constexpr float button_height = 24.0f;

    if (available.size.x <= 0.0f || available.size.y <= 0.0f)
    {
        return ViewportToolbarAction::None;
    }

    ImGui::SetNextWindowPos(available.position, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(available.size.x, toolbar_height), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg));

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                   ImGuiWindowFlags_NoScrollWithMouse;

    ViewportToolbarAction action = ViewportToolbarAction::None;
    bool camera_changed = false;

    if (ImGui::Begin("##CameraViewportToolbar", nullptr, flags))
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        // Camera selection
        center_vertically(button_height);

        constexpr float icon_size = 16.0f;
        center_vertically(icon_size);
        const ImVec2 icon_position = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(icon_size, icon_size));
        icons::draw_camera(ImGui::GetWindowDrawList(), icon_position, icon_size,
                           ImGui::GetColorU32(ImGuiCol_TextDisabled));

        ImGui::SameLine(0.0f, 4.0f);

        draw_camera_picker(viewport, camera_changed);

        ImGui::SameLine(0.0f, 6.0f);

        center_vertically(button_height);

        const bool supports_auto = viewport.camera().entity == m_editor_camera;
        const bool auto_enabled = supports_auto && viewport.auto_aspect_ratio();
        const char* aspect_label = auto_enabled ? "Auto" : viewport.aspect_ratio_label();

        if (flat_picker_button("##AspectRatio", aspect_label))
        {
            ImGui::OpenPopup("##AspectRatioPresets");
        }

        if (ImGui::BeginPopup("##AspectRatioPresets"))
        {
            if (supports_auto)
            {
                if (ImGui::Selectable("Auto", auto_enabled))
                {
                    viewport.set_auto_aspect_ratio(true);
                }

                ImGui::Separator();
            }

            const auto active_preset = viewport.aspect_ratio_preset();

            for (const auto& info : aspect_ratio_presets)
            {
                const bool selected = !auto_enabled && active_preset && *active_preset == info.preset;
                if (ImGui::Selectable(info.label, selected))
                {
                    if (supports_auto)
                    {
                        viewport.set_auto_aspect_ratio(false);
                    }

                    viewport.set_aspect_ratio(info.preset, !supports_auto);
                }

                if (selected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }

            ImGui::EndPopup();
        }

        widgets::bar_separator();

        draw_transform_tools(gizmo);

        // Right-side controls
        constexpr float button_size = 24.0f;
        constexpr float spacing = 4.0f;

        // Overlay button + chevron + internal spacing
        constexpr float overlay_width = button_size + 18.0f + 1.0f;

        // bar_separator() uses 8px spacing on each
        // side of a 1px separator
        constexpr float separator_width = 8.0f + 1.0f + 8.0f;

        // Scene pipeline picker, overlays, separator, expanded and immersive buttons
        const float pipeline_picker_width = flat_picker_width(scene_pipeline_label(pipelines, active_pipeline));
        const bool has_debug = visualizations && !visualizations->entries().empty();
        const auto* active_debug = has_debug ? visualizations->active() : nullptr;
        const char* debug_label = active_debug ? active_debug->name.c_str() : "Debug: None";
        const float debug_width = has_debug ? flat_picker_width(debug_label) + spacing : 0.0f;
        const float controls_width = pipeline_picker_width + spacing + debug_width + overlay_width + separator_width +
                                     button_size * 2.0f + spacing;

        ImGui::SameLine();

        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),
                                      ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - controls_width));

        // Scene rendering mode
        ImGui::BeginDisabled(!allow_pipeline_selection);
        if (draw_scene_pipeline_picker(pipelines, active_pipeline, requested_pipeline, allow_pipeline_selection))
            action = ViewportToolbarAction::InspectPipeline;
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, spacing);

        if (has_debug)
        {
            center_vertically(button_height);
            if (flat_picker_button("##DebugVisualization", debug_label))
                ImGui::OpenPopup("##DebugVisualizationOptions");

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));
            const float width = std::max(290.0f, ImGui::GetFontSize() * 16.0f);
            ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f),
                                                ImVec2(width, ImGui::GetMainViewport()->WorkSize.y * 0.70f));
            if (ImGui::BeginPopup("##DebugVisualizationOptions"))
            {
                ImGui::PushID("DebugVisualizations");
                draw_debug_picker(*visualizations);
                ImGui::PopID();
                ImGui::EndPopup();
            }
            ImGui::PopStyleVar(2);
            ImGui::SameLine(0.0f, spacing);
        }

        // Overlay controls
        draw_overlay_tools(highlights);

        widgets::bar_separator();

        center_vertically(button_size);

        // Expanded viewport
        if (toolbar_icon_button("##ExpandedViewport",
                                viewport.is_expanded() ? "Restore Workspace (F11)" : "Expand Viewport (F11)",
                                ImVec2(button_size, button_size), [&](ImDrawList* draw, ImVec2 center, ImU32 color)
                                { icons::draw_expanded_view(draw, center, viewport.is_expanded(), color); }))
        {
            action = ViewportToolbarAction::ToggleExpanded;
        }

        ImGui::SameLine(0.0f, spacing);

        center_vertically(button_size);

        // Immersive viewport
        if (toolbar_icon_button("##ImmersiveViewport", "Immersive View (Shift + F11)\nPress Esc to return",
                                ImVec2(button_size, button_size), [&](ImDrawList* draw, ImVec2 center, ImU32 color)
                                { icons::draw_fullscreen(draw, center, false, color); }))
        {
            action = ViewportToolbarAction::ToggleImmersive;
        }
    }

    ImGui::End();

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(5);

    if (camera_changed && action != ViewportToolbarAction::InspectPipeline)
        action = ViewportToolbarAction::CameraChanged;

    return action;
}

void ViewportToolbar::draw_camera_picker(CameraViewport& viewport, bool& changed)
{
    const CameraSelection active = viewport.camera();
    const CameraSelection editor_perspective{m_editor_camera, omega::CameraType::Perspective};
    const CameraSelection editor_orthographic{m_editor_camera, omega::CameraType::Orthographic};
    const bool editor_selected = active.entity == m_editor_camera;

    const auto editor_camera_label = [](const CameraSelection& selection)
    {
        const char* type = selection.type == omega::CameraType::Perspective ? "Perspective" : "Orthographic";

        return std::string("Editor Camera") + " - " + type;
    };

    const auto camera_label = [](const CameraSelection& selection)
    {
        const char* type = selection.type == omega::CameraType::Perspective ? "Perspective" : "Orthographic";

        return "Entity " + std::to_string(selection.entity.index) + " - " + type;
    };

    const std::string label = editor_selected ? editor_camera_label(active) : camera_label(active);

    center_vertically(24.0f);

    if (flat_picker_button("##CameraPicker", label.c_str()))
        ImGui::OpenPopup("##CameraSelection");

    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Select viewport camera");

    if (!ImGui::BeginPopup("##CameraSelection"))
        return;

    const auto draw_editor_camera = [&](const char* name, CameraSelection selection)
    {
        const bool selected = viewport.camera() == selection;

        if (ImGui::Selectable(name, selected) && !selected)
        {
            viewport.set_camera(selection);
            changed = true;
        }

        if (selected)
            ImGui::SetItemDefaultFocus();
    };

    draw_editor_camera("Editor Camera - Perspective", editor_perspective);
    draw_editor_camera("Editor Camera - Orthographic", editor_orthographic);

    ImGui::Separator();

    const auto draw_cameras = [&](const auto& entities, omega::CameraType type)
    {
        for (omega::Entity entity : entities)
        {
            if (entity == m_editor_camera || viewport.is_internal_camera(entity))
                continue;

            const CameraSelection selection{entity, type};
            const bool selected = active == selection;
            const std::string name = camera_label(selection);

            if (ImGui::Selectable(name.c_str(), selected) && !selected)
            {
                viewport.set_camera(selection);
                changed = true;
            }

            if (selected)
                ImGui::SetItemDefaultFocus();
        }
    };

    draw_cameras(m_components->entities_with<omega::PerspectiveCamera>(), omega::CameraType::Perspective);

    draw_cameras(m_components->entities_with<omega::OrthogonalCamera>(), omega::CameraType::Orthographic);

    ImGui::EndPopup();
}

bool ViewportToolbar::draw_scene_pipeline_picker(const omega::ScenePipelineRegistry& pipelines,
                                                 std::string_view active_pipeline,
                                                 std::optional<std::string>& requested_pipeline, bool allow_edit)
{
    const auto& entries = pipelines.entries();
    const char* label = scene_pipeline_label(pipelines, active_pipeline);

    center_vertically(24.0f);
    if (flat_picker_button("##ScenePipelinePicker", label))
        ImGui::OpenPopup("##ScenePipelineSelection");

    const bool can_edit = allow_edit && !active_pipeline.empty();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", can_edit ? "Select scene rendering pipeline. Right-click to edit."
                                         : "Select scene rendering pipeline");

    if (can_edit && ImGui::BeginPopupContextItem("##ScenePipelineActions", ImGuiPopupFlags_MouseButtonRight))
    {
        const bool edit = widgets::icon_menu_item("Edit", icons::draw_rename);
        ImGui::EndPopup();
        return edit;
    }

    if (!ImGui::BeginPopup("##ScenePipelineSelection"))
        return false;

    if (entries.empty())
        ImGui::TextDisabled("No scene pipelines registered");

    for (const auto& entry : entries)
    {
        ImGui::PushID(entry.id.c_str());
        const bool selected = entry.id == active_pipeline;

        if (ImGui::Selectable(entry.name.c_str(), selected) && !selected)
            requested_pipeline = entry.id;

        if (selected)
            ImGui::SetItemDefaultFocus();

        ImGui::PopID();
    }

    ImGui::EndPopup();
    return false;
}

void ViewportToolbar::draw_transform_tools(TransformGizmo& gizmo)
{
    const auto is_active = [&gizmo](ImGuizmo::OPERATION operation)
    {
        return gizmo.enabled() && gizmo.operation() == operation;
    };

    if (operation_button("##Translate", is_active(ImGuizmo::TRANSLATE) ? "Disable Translate (Q)" : "Translate (W)",
                         is_active(ImGuizmo::TRANSLATE), icons::draw_translate))
    {
        gizmo.toggle_operation(ImGuizmo::TRANSLATE);
    }

    ImGui::SameLine(0.0f, 2.0f);

    if (operation_button("##Rotate", is_active(ImGuizmo::ROTATE) ? "Disable Rotate (Q)" : "Rotate (E)",
                         is_active(ImGuizmo::ROTATE), icons::draw_rotate))
    {
        gizmo.toggle_operation(ImGuizmo::ROTATE);
    }

    ImGui::SameLine(0.0f, 2.0f);

    if (operation_button("##Scale", is_active(ImGuizmo::SCALE) ? "Disable Scale (Q)" : "Scale (R)",
                         is_active(ImGuizmo::SCALE), icons::draw_scale))
    {
        gizmo.toggle_operation(ImGuizmo::SCALE);
    }

    widgets::bar_separator();

    // Toggle snapping using the same button style as the transform tools
    if (operation_button("##SnapToggle", gizmo.snapping_enabled() ? "Disable snapping" : "Enable snapping",
                         gizmo.snapping_enabled(), icons::draw_snap))
    {
        gizmo.set_snapping_enabled(!gizmo.snapping_enabled());
    }

    // Snapping configuration dropdown
    constexpr ImVec2 settings_size{18.0f, 24.0f};

    ImGui::SameLine(0.0f, 1.0f);

    center_vertically(settings_size.y);

    if (toolbar_icon_button("##SnapOptions", "Snapping settings", settings_size,
                            [](ImDrawList* draw, ImVec2 center, ImU32 color)
                            { icons::draw_chevron(draw, center, true, color); }))
    {
        ImGui::OpenPopup("##SnapSettings");
    }

    // Override inherited toolbar spacing
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));

    ImGui::SetNextWindowSizeConstraints(ImVec2(290.0f, 0.0f), ImVec2(290.0f, std::numeric_limits<float>::max()));

    if (ImGui::BeginPopup("##SnapSettings"))
    {
        draw_viewport_snap_settings(gizmo);

        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(2);
}

void ViewportToolbar::draw_overlay_tools(SelectionHighlightSettings& settings)
{
    // Master visibility toggle
    if (operation_button("##ToggleOverlays",
                         settings.enabled ? "Hide selection highlights" : "Show selection highlights", settings.enabled,
                         icons::draw_overlays))
    {
        settings.enabled = !settings.enabled;
    }

    // Configuration dropdown
    constexpr ImVec2 settings_size{18.0f, 24.0f};

    ImGui::SameLine(0.0f, 1.0f);

    center_vertically(settings_size.y);

    if (toolbar_icon_button("##OverlayOptions", "Viewport overlay settings", settings_size,
                            [](ImDrawList* draw, ImVec2 center, ImU32 color)
                            { icons::draw_chevron(draw, center, true, color); }))
    {
        ImGui::OpenPopup("##ViewportOverlaySettings");
    }

    // Override the toolbar's zero vertical padding and
    // spacing for the popup content
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));

    ImGui::SetNextWindowSizeConstraints(ImVec2(290.0f, 0.0f), ImVec2(290.0f, std::numeric_limits<float>::max()));

    if (ImGui::BeginPopup("##ViewportOverlaySettings"))
    {
        draw_viewport_overlay_settings(settings);

        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(2);
}

} // namespace omega_editor
