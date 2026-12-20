#ifndef OMEGA_EDITOR_VECTOR_EDITOR_HPP
#define OMEGA_EDITOR_VECTOR_EDITOR_HPP

#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/icons/icons.hpp>

#include <imgui.h>

#include <array>
#include <cstddef>
#include <optional>
#include <algorithm>
#include <cstring>

namespace omega_editor::widgets
{

enum class VectorEditorMode
{
    Drag,
    Slider
};

struct VectorEditorOptions
{
    float speed = 0.1f;

    float min_value = 0.0f;
    float max_value = 0.0f;

    const char* format = "%.3f";

    ImGuiSliderFlags flags = ImGuiSliderFlags_None;

    // When provided, clicking an axis label resets that component
    std::optional<std::array<float, 4>> reset_values;

    VectorEditorMode mode = VectorEditorMode::Drag;

    std::array<const char*, 4> component_labels = {"X", "Y", "Z", "W"};
    bool* active = nullptr;
};

namespace
{

constexpr std::array<ImVec4, 4> axis_colors = {{
    {0.851f, 0.459f, 0.459f, 1.0f}, // X
    {0.471f, 0.714f, 0.545f, 1.0f}, // Y
    {0.447f, 0.600f, 0.851f, 1.0f}, // Z
    {0.667f, 0.553f, 0.847f, 1.0f}  // W
}};

inline ImVec4 axis_background(const ImVec4& color, float strength)
{
    const ImVec4 base = ImGui::GetStyleColorVec4(ImGuiCol_FrameBg);

    return {base.x + (color.x - base.x) * strength, base.y + (color.y - base.y) * strength,
            base.z + (color.z - base.z) * strength, base.w};
}

inline float preferred_axis_width()
{
    const fonts::ScopedFont font(fonts::medium());

    return std::max(ImGui::GetFrameHeight(), ImGui::CalcTextSize("W").x + ImGui::GetStyle().FramePadding.x);
}

inline bool draw_axis_label(const char* label, const ImVec2& size, const ImVec4& color, const float* reset_value)
{
    const fonts::ScopedFont font(fonts::medium());

    const ImVec4 background = axis_background(color, 0.14f);
    const ImVec4 hovered_background = axis_background(color, 0.25f);
    const ImVec4 active_background = axis_background(color, 0.35f);

    // Interactive axis label
    if (reset_value)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, background);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered_background);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, active_background);

        const bool pressed = ImGui::Button("##ResetAxis", size);

        ImGui::PopStyleColor(3);

        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        if (ImGui::IsItemVisible())
        {
            const ImVec2 min = ImGui::GetItemRectMin();
            const ImVec2 max = ImGui::GetItemRectMax();

            ImDrawList* draw = ImGui::GetWindowDrawList();

            draw->PushClipRect(min, max, true);

            if (hovered || active)
            {
                const float icon_size = std::min(16.0f, std::min(size.x, size.y) * 0.8f);
                const ImVec2 position{min.x + (size.x - icon_size) * 0.5f, min.y + (size.y - icon_size) * 0.5f};
                icons::draw_reset(draw, position, icon_size, ImGui::GetColorU32(color));
            }
            else
            {
                const ImVec2 text_size = ImGui::CalcTextSize(label);
                const ImVec2 position{min.x + (size.x - text_size.x) * 0.5f, min.y + (size.y - text_size.y) * 0.5f};
                draw->AddText(position, ImGui::GetColorU32(color), label);
            }

            draw->PopClipRect();
        }

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        {
            ImGui::SetTooltip("Reset %s to %.6g", label, *reset_value);
        }

        return pressed;
    }

    // Non-interactive axis label
    ImGui::Dummy(size);

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const ImVec2 text_size = ImGui::CalcTextSize(label);

        const ImVec2 text_position{min.x + (size.x - text_size.x) * 0.5f, min.y + (size.y - text_size.y) * 0.5f};

        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        draw_list->AddRectFilled(min, max, ImGui::GetColorU32(background), ImGui::GetStyle().FrameRounding);

        draw_list->PushClipRect(min, max, true);

        draw_list->AddText(text_position, ImGui::GetColorU32(color), label);

        draw_list->PopClipRect();
    }

    return false;
}

inline bool edit_vector_component(std::size_t index, float& value, float width, const VectorEditorOptions& options)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    const char* axis_label = options.component_labels[index];
    const ImVec4& axis_color = axis_colors[index];

    const float frame_height = ImGui::GetFrameHeight();
    const float axis_width = std::min(preferred_axis_width(), std::max(1.0f, width * 0.4f));

    constexpr float inner_spacing = 1.0f;

    const float field_width = std::max(1.0f, width - axis_width - inner_spacing);
    const float* reset_value = options.reset_values ? &(*options.reset_values)[index] : nullptr;

    bool changed = false;

    ImGui::PushID(static_cast<int>(index));
    ImGui::BeginGroup();

    // Axis label and optional reset button
    if (draw_axis_label(axis_label, ImVec2(axis_width, frame_height), axis_color, reset_value))
    {
        if (reset_value && value != *reset_value)
        {
            value = *reset_value;
            changed = true;
        }
    }

    ImGui::SameLine(0.0f, inner_spacing);

    // Numeric field
    ImGui::SetNextItemWidth(field_width);

    switch (options.mode)
    {
    case VectorEditorMode::Drag:

        changed |= ImGui::DragFloat("##value", &value, options.speed, options.min_value, options.max_value,
                                    options.format, options.flags);

        break;

    case VectorEditorMode::Slider:

        changed |=
            ImGui::SliderFloat("##value", &value, options.min_value, options.max_value, options.format, options.flags);

        break;
    }

    if (options.active)
        *options.active |= ImGui::IsItemActive();

    ImGui::EndGroup();
    ImGui::PopID();

    return changed;
}

} // namespace

inline bool edit_vector(const char* label, float* const* components, std::size_t component_count,
                        const VectorEditorOptions& options)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    bool changed = false;

    ImGui::PushID(label);
    ImGui::BeginGroup();

    // Property label
    // Support hidden labels and custom IDs using "##"
    const char* label_end = std::strstr(label, "##");

    if (*label != '\0' && label_end != label)
        ImGui::TextUnformatted(label, label_end);

    // Component layout
    const float available_width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float component_spacing = style.ItemSpacing.x;

    const float min_field_width = ImGui::CalcTextSize("-0.000").x + style.FramePadding.x * 2.0f;
    const float min_component_width = preferred_axis_width() + min_field_width + 1.0f;

    const float required_width = min_component_width * static_cast<float>(component_count) +
                                 component_spacing * static_cast<float>(component_count - 1);

    // Use either a single row or a single column
    const bool horizontal = available_width >= required_width;

    const float component_width =
        horizontal ? (available_width - component_spacing * static_cast<float>(component_count - 1)) /
                         static_cast<float>(component_count)
                   : available_width;

    // Draw components
    for (std::size_t i = 0; i < component_count; ++i)
    {
        if (horizontal && i > 0)
            ImGui::SameLine(0.0f, component_spacing);

        changed |= edit_vector_component(i, *components[i], component_width, options);
    }

    ImGui::EndGroup();
    ImGui::PopID();

    return changed;
}

template <typename T> bool edit_vec2(const char* label, T& value, const VectorEditorOptions& options = {})
{
    float* components[] = {&value.x, &value.y};

    return edit_vector(label, components, 2, options);
}

template <typename T> bool edit_vec3(const char* label, T& value, const VectorEditorOptions& options = {})
{
    float* components[] = {&value.x, &value.y, &value.z};

    return edit_vector(label, components, 3, options);
}

template <typename T> bool edit_vec4(const char* label, T& value, const VectorEditorOptions& options = {})
{
    float* components[] = {&value.x, &value.y, &value.z, &value.w};

    return edit_vector(label, components, 4, options);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_VECTOR_EDITOR_HPP
