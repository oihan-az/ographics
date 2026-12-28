#include <omega_editor/component_editor/component_icons.hpp>
#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/layout/viewport_icons.hpp>
#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/layout/status_bar.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <algorithm>
#include <cstdio>
#include <string_view>

namespace
{

using namespace omega_editor;

struct StatusItem
{
    std::string_view label;
    std::string_view value;

    icons::DrawIcon icon = nullptr;
    ImU32 accent = 0;
};

float text_width(std::string_view text)
{
    if (text.empty())
        return 0.0f;

    return ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
}

float item_width(const StatusItem& item)
{
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;

    float width = 0.0f;

    if (item.icon)
        width += ImGui::GetTextLineHeight() + spacing;

    if (!item.label.empty())
        width += text_width(item.label) + spacing;

    {
        const fonts::ScopedFont font(fonts::medium());

        width += text_width(item.value);
    }

    return width;
}

float draw_text(ImDrawList& draw, float x, float center_y, std::string_view text, ImU32 color)
{
    if (text.empty())
        return x;

    const float text_height = ImGui::GetTextLineHeight();

    draw.AddText(ImVec2(x, center_y - text_height * 0.5f), color, text.data(), text.data() + text.size());

    return x + text_width(text);
}

void draw_item(ImDrawList& draw, const StatusItem& item, float x, float center_y)
{
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;

    const ImU32 label_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

    const ImU32 value_color = item.accent ? item.accent : ImGui::GetColorU32(ImGuiCol_Text);

    // Optional icon
    if (item.icon)
    {
        const float icon_size = ImGui::GetTextLineHeight();

        item.icon(&draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, item.accent ? item.accent : label_color);

        x += icon_size + spacing;
    }

    // Secondary label
    if (!item.label.empty())
    {
        x = draw_text(draw, x, center_y, item.label, label_color);

        x += spacing;
    }

    // Primary value
    {
        const fonts::ScopedFont font(fonts::medium());

        draw_text(draw, x, center_y, item.value, value_color);
    }
}

void draw_separator(ImDrawList& draw, float x, float center_y)
{
    const float half_height = ImGui::GetTextLineHeight() * 0.35f;

    draw.AddLine(ImVec2(x, center_y - half_height), ImVec2(x, center_y + half_height),
                 ImGui::GetColorU32(ImGuiCol_Separator));
}

icons::DrawIcon history_icon(SceneDocument::HistoryIcon action)
{
    using Icon = SceneDocument::HistoryIcon;
    switch (action)
    {
    case Icon::Transform:
        return icons::draw_transform;
    case Icon::Camera:
        return icons::draw_camera;
    case Icon::Rename:
        return icons::draw_rename;
    case Icon::Reparent:
        return icons::draw_translate;
    case Icon::Create:
        return icons::draw_plus;
    case Icon::Delete:
        return icons::draw_delete;
    case Icon::DeleteHierarchy:
        return icons::draw_delete_hierarchy;
    case Icon::Prefab:
        return icons::draw_prefab;
    case Icon::AddComponent:
        return icons::draw_plus;
    case Icon::RemoveComponent:
        return icons::draw_delete;
    case Icon::Component:
        return icons::draw_default_component;
    case Icon::Material:
        return icons::draw_settings;
    case Icon::RenderFeature:
        return icons::draw_pipeline;
    }

    return icons::draw_default_component;
}

void draw_history_step(ImDrawList* draw, ImVec2 position, float size, ImU32 color, bool forward)
{
    const auto at = [&](float x, float y)
    {
        return ImVec2(position.x + (forward ? 1.0f - x : x) * size, position.y + y * size);
    };
    const float stroke = std::max(1.0f, size * 0.095f);
    draw->AddBezierCubic(at(0.20f, 0.42f), at(0.70f, 0.23f), at(0.88f, 0.53f), at(0.75f, 0.79f), color, stroke);
    draw->AddLine(at(0.20f, 0.42f), at(0.39f, 0.19f), color, stroke);
    draw->AddLine(at(0.20f, 0.42f), at(0.43f, 0.53f), color, stroke);
}

void draw_undo(ImDrawList* draw, ImVec2 position, float size, ImU32 color)
{
    draw_history_step(draw, position, size, color, false);
}

void draw_redo(ImDrawList* draw, ImVec2 position, float size, ImU32 color)
{
    draw_history_step(draw, position, size, color, true);
}

void history_row(const char* label, icons::DrawIcon icon, bool current, bool saved, bool future)
{
    const auto size = ImGui::GetTextLineHeight();
    const auto position = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, size + ImGui::GetStyle().FramePadding.y));
    if (ImGui::IsItemVisible())
    {
        auto* draw = ImGui::GetWindowDrawList();
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        const float y = (min.y + max.y - size) * 0.5f;
        const auto color = ImGui::GetColorU32(future ? ImGuiCol_TextDisabled : ImGuiCol_Text);
        if (current)
            draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_Header), ImGui::GetStyle().FrameRounding);
        const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
        const float right = saved ? max.x - text_width("Saved") - spacing : max.x;

        icon(draw, ImVec2(position.x, y), size, color);
        draw->PushClipRect(ImVec2(position.x, min.y), ImVec2(right, max.y), true);
        draw->AddText(ImVec2(position.x + size + spacing, y), color, label);
        draw->PopClipRect();

        if (saved)
            draw->AddText(ImVec2(right, y), ImGui::GetColorU32(ImGuiCol_TextDisabled), "Saved");
    }
}

bool history_button(const char* id, icons::DrawIcon icon, const char* tooltip, float size)
{
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size), ImGuiButtonFlags_EnableNav);
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    auto* draw = ImGui::GetWindowDrawList();
    if (hovered)
    {
        const auto background = held ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered;
        draw->AddRectFilled(min, max, ImGui::GetColorU32(background), 4.0f);
    }
    const float icon_size = std::min(size, 16.0f);
    const float padding = (size - icon_size) * 0.5f;
    icon(draw, ImVec2(min.x + padding, min.y + padding), icon_size,
         ImGui::GetColorU32(hovered || held ? ImGuiCol_Text : ImGuiCol_TextDisabled));

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", tooltip);

    return clicked;
}

icons::DrawIcon entry_icon(const SceneDocument& document, std::size_t index, const ComponentEditorRegistry& components,
                           const RenderFeatureEditorRegistry& features)
{
    const auto type = document.history_item_type(index);
    if (type != typeid(void))
    {
        for (const auto& editor : components.editors())
        {
            if (editor.type == type && editor.icon)
                return editor.icon;
        }

        if (const auto* feature = features.find(type); feature && feature->icon)
            return feature->icon;
    }

    return history_icon(document.history_icon(index));
}

void render_history(SceneDocument& document, bool input_blocked, float button_size,
                    const ComponentEditorRegistry& components, const RenderFeatureEditorRegistry& features)
{
    const auto position = document.history_position();
    const auto count = document.history_size();
    const bool can_replay = !input_blocked && !document.is_transform_editing();

    const auto tooltip = [&](bool forward)
    {
        if (forward ? position == count : position == 0)
            return std::string(forward ? "Nothing to redo" : "Nothing to undo");

        return (forward ? "Redo " : "Undo ") + document.history_label(forward ? position : position - 1) +
               (forward ? " (Ctrl+Y)" : " (Ctrl+Z)");
    };

    ImGui::BeginDisabled(!can_replay || position == 0);
    if (history_button("##Undo", draw_undo, tooltip(false).c_str(), button_size))
        document.request_history(false);
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::BeginDisabled(!can_replay || position == count);
    if (history_button("##Redo", draw_redo, tooltip(true).c_str(), button_size))
        document.request_history(true);
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::BeginDisabled(input_blocked);
    if (history_button("##History", icons::draw_history, "Edit history", button_size))
        ImGui::OpenPopup("##SceneHistory");
    ImGui::EndDisabled();

    ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 0.0f),
                                        ImVec2(420.0f, ImGui::GetTextLineHeightWithSpacing() * 15.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
    if (ImGui::BeginPopup("##SceneHistory"))
    {
        if (input_blocked)
            ImGui::CloseCurrentPopup();

        const bool opening = ImGui::IsWindowAppearing();
        ImGui::TextUnformatted("Edit History");
        ImGui::Separator();
        if (!document.history_error().empty())
            ImGui::TextWrapped("%s", document.history_error().c_str());

        const auto saved = document.saved_history_position();
        ImGui::PushID("start");
        history_row("Start", icons::draw_history, position == 0, saved == 0, false);
        ImGui::PopID();
        for (std::size_t i = 0; i < count; ++i)
        {
            ImGui::PushID(static_cast<int>(i));
            history_row(document.history_label(i).c_str(), entry_icon(document, i, components, features),
                        position == i + 1, saved == i + 1, i >= position);
            ImGui::PopID();
        }

        if (opening)
            ImGui::SetScrollHereY(1.0f);
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

} // namespace

namespace omega_editor
{

float StatusBar::height() const
{
    return ImGui::GetFrameHeight() + 2.0f;
}

void StatusBar::render(const PanelBounds& bounds, const StatusBarData& data, SceneDocument& document,
                       bool input_blocked, const ComponentEditorRegistry& components,
                       const RenderFeatureEditorRegistry& features) const
{
    if (bounds.width <= 0.0f || bounds.height <= 0.0f)
        return;

    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImGui::SetNextWindowPos(ImVec2(bounds.x, bounds.y), ImGuiCond_Always);

    ImGui::SetNextWindowSize(ImVec2(bounds.width, bounds.height), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg));

    const fonts::ScopedFont font(fonts::regular());

    if (ImGui::Begin("##EditorStatusBar", nullptr, flags))
    {
        ImDrawList& draw = *ImGui::GetWindowDrawList();

        const ImGuiStyle& style = ImGui::GetStyle();

        const ImVec2 min = ImGui::GetWindowPos();
        const ImVec2 size = ImGui::GetWindowSize();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const float center_y = min.y + size.y * 0.5f;

        const float padding = style.FramePadding.x * 2.0f;
        const float group_spacing = style.ItemSpacing.x * 2.0f;

        // Format status values
        const std::string entity_count = std::to_string(data.entity_count);

        char viewport_text[64];

        std::snprintf(viewport_text, sizeof(viewport_text), "%.0f x %.0f", data.viewport_size.x, data.viewport_size.y);

        char fps_text[32] = "-- FPS";
        char frame_time_text[32] = "-- ms";

        if (data.fps > 0.0f)
        {
            std::snprintf(fps_text, sizeof(fps_text), "%.0f FPS", data.fps);

            std::snprintf(frame_time_text, sizeof(frame_time_text), "%.2f ms", 1000.0f / data.fps);
        }

        // Available horizontal region
        const float left_limit = min.x + padding;
        const float right_limit = max.x - padding;

        float right = right_limit;
        bool has_right_item = false;

        // Right-aligned items
        const auto draw_right = [&](const StatusItem& item)
        {
            const float width = item_width(item);

            const float spacing = has_right_item ? group_spacing : 0.0f;

            const float x = right - spacing - width;

            // Hide lower-priority items when space is limited
            if (x < left_limit)
                return;

            if (has_right_item)
            {
                draw_separator(draw, right - spacing * 0.5f, center_y);
            }

            draw_item(draw, item, x, center_y);

            right = x;
            has_right_item = true;
        };

        // Render from right to left, in priority order
        if (data.console_errors != 0)
        {
            const auto count = std::to_string(data.console_errors);
            draw_right({"Errors", count, icons::draw_close, ImGui::GetColorU32(semantic_colors::error)});
        }
        if (data.console_warnings != 0)
        {
            const auto count = std::to_string(data.console_warnings);
            draw_right({"Warnings", count, icons::draw_warning, ImGui::GetColorU32(semantic_colors::warning)});
        }
        draw_right({"", fps_text});
        draw_right({"", frame_time_text});
        draw_right({"Viewport", viewport_text});

        // Left-aligned items
        float left = left_limit;
        const float button_size = std::min(ImGui::GetFrameHeight(), size.y);
        const float history_width = button_size * 3.0f + style.ItemInnerSpacing.x * 2.0f;
        if (left + history_width <= right)
        {
            ImGui::SetCursorScreenPos(ImVec2(left, center_y - button_size * 0.5f));
            render_history(document, input_blocked, button_size, components, features);
            left += history_width + group_spacing;
        }

        const float left_max = std::max(left_limit, right - group_spacing);

        draw.PushClipRect(ImVec2(left_limit, min.y), ImVec2(left_max, max.y), true);

        const StatusItem entities{"Entities", entity_count, icons::draw_entity};

        draw_item(draw, entities, left, center_y);

        left += item_width(entities);

        if (!data.selected_object.empty() && left + group_spacing < left_max)
        {
            draw_separator(draw, left + group_spacing * 0.5f, center_y);

            left += group_spacing;

            draw_item(draw, {"Selected", data.selected_object}, left, center_y);
        }

        draw.PopClipRect();
    }

    ImGui::End();

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(4);
}

} // namespace omega_editor
