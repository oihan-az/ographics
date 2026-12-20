#include <omega_editor/icons/icons.hpp>
#include <omega_editor/layout/status_bar.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/ui/fonts.hpp>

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

    const ImU32 value_color = ImGui::GetColorU32(ImGuiCol_Text);

    // Optional icon
    if (item.icon)
    {
        const float icon_size = ImGui::GetTextLineHeight();

        item.icon(&draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, label_color);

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

} // namespace

namespace omega_editor
{

float StatusBar::height() const
{
    return ImGui::GetFrameHeight() + 2.0f;
}

void StatusBar::render(const PanelBounds& bounds, const StatusBarData& data, SceneDocument& document,
                       bool input_blocked) const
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
        draw_right({"", fps_text});
        draw_right({"", frame_time_text});
        draw_right({"Viewport", viewport_text});

        // Left-aligned items
        float left = left_limit;
        const auto undo_count = document.history_position();
        const auto redo_count = document.history_size() - undo_count;
        const std::string history_button =
            "Undo " + std::to_string(undo_count) + "  /  Redo " + std::to_string(redo_count) + "###SceneHistoryButton";
        const float button_width =
            ImGui::CalcTextSize(history_button.c_str(), nullptr, true).x + 2.0f * style.FramePadding.x;
        if (left + button_width <= right)
        {
            ImGui::SetCursorScreenPos(ImVec2(left, center_y - ImGui::GetFrameHeight() * 0.5f));
            ImGui::BeginDisabled(input_blocked);
            if (ImGui::SmallButton(history_button.c_str()))
                ImGui::OpenPopup("##SceneHistory");
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered())
            {
                const auto position = document.history_position();
                ImGui::SetTooltip("Undo: %s\nRedo: %s",
                                  position > 0 ? document.history_label(position - 1).c_str() : "—",
                                  position < document.history_size() ? document.history_label(position).c_str() : "—");
            }

            const float history_height = ImGui::GetTextLineHeightWithSpacing() * 14.0f;
            ImGui::SetNextWindowSizeConstraints(ImVec2(220.0f, 0.0f), ImVec2(420.0f, history_height));
            if (ImGui::BeginPopup("##SceneHistory"))
            {
                if (input_blocked)
                    ImGui::CloseCurrentPopup();

                const auto position = document.history_position();
                const bool can_replay = !input_blocked && !document.is_transform_editing();
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, can_replay && position > 0))
                    document.undo();
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, can_replay && position < document.history_size()))
                    document.redo();

                if (!document.history_error().empty())
                    ImGui::TextWrapped("%s", document.history_error().c_str());

                ImGui::Separator();
                const auto current = document.history_position();
                const auto saved = document.saved_history_position();
                ImGui::BulletText("Start%s%s", current == 0 ? " (current)" : "", saved == 0 ? " (saved)" : "");
                for (std::size_t index = 0; index < document.history_size(); ++index)
                {
                    ImGui::BeginDisabled(index >= current);
                    ImGui::BulletText("%s%s%s", document.history_label(index).c_str(),
                                      current == index + 1 ? " (current)" : "", saved == index + 1 ? " (saved)" : "");
                    ImGui::EndDisabled();
                }
                ImGui::EndPopup();
            }

            left += button_width + group_spacing;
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
