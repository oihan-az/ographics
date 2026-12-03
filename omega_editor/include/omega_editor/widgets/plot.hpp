#ifndef OMEGA_EDITOR_PLOT_HPP
#define OMEGA_EDITOR_PLOT_HPP

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace omega_editor::widgets
{

inline constexpr uint32_t plot_sample_count = 128;

struct PlotArea
{
    ImDrawList* draw = nullptr;
    ImVec2 min;
    ImVec2 max;
    bool hovered = false;

    float width() const
    {
        return max.x - min.x;
    }

    float height() const
    {
        return max.y - min.y;
    }

    ImVec2 point(float x, float y) const
    {
        return ImVec2(min.x + x * width(), max.y - y * height());
    }

    float mouse_fraction() const
    {
        return std::clamp((ImGui::GetMousePos().x - min.x) / width(), 0.0f, 1.0f);
    }
};

inline PlotArea begin_plot(const char* id, float height, bool grid = true)
{
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float font_size = ImGui::GetFontSize();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(width, height));

    PlotArea plot{};
    plot.draw = ImGui::GetWindowDrawList();
    const float left_margin = std::min(font_size * 3.2f, width * 0.23f);
    const float right_margin = std::min(font_size * 1.2f, width * 0.08f);
    plot.min = ImVec2(origin.x + left_margin, origin.y + 4.0f);
    plot.max = ImVec2(origin.x + width - right_margin, origin.y + height - font_size - 8.0f);
    plot.hovered = ImGui::IsItemHovered() && ImGui::IsMouseHoveringRect(plot.min, plot.max);
    plot.draw->AddRectFilled(plot.min, plot.max, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);

    if (grid)
    {
        const ImU32 grid_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.2f);
        for (uint32_t i = 1; i < 4; ++i)
        {
            const float t = float(i) / 4.0f;
            plot.draw->AddLine(plot.point(t, 0.0f), plot.point(t, 1.0f), grid_color);
            plot.draw->AddLine(plot.point(0.0f, t), plot.point(1.0f, t), grid_color);
        }
    }

    plot.draw->AddRect(plot.min, plot.max, ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
    return plot;
}

inline void draw_plot_axes(const PlotArea& plot, float x_min, float x_max, float y_min, float y_max, bool vertical_axis = true)
{
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const uint32_t tick_count = plot.width() >= 180.0f ? 4u : 2u;

    for (uint32_t i = 0; i <= tick_count; ++i)
    {
        const float t = float(i) / float(tick_count);
        char label[32]{};
        std::snprintf(label, sizeof(label), "%.3g", std::lerp(x_min, x_max, t));
        const ImVec2 size = ImGui::CalcTextSize(label);
        const ImVec2 position = plot.point(t, 0.0f);
        plot.draw->AddText(ImVec2(position.x - size.x * 0.5f, position.y + 4.0f), color, label);
    }

    if (!vertical_axis)
        return;

    for (uint32_t i = 0; i <= 2; ++i)
    {
        const float t = float(i) / 2.0f;
        char label[32]{};
        std::snprintf(label, sizeof(label), "%.3g", std::lerp(y_min, y_max, t));
        const ImVec2 size = ImGui::CalcTextSize(label);
        const ImVec2 position = plot.point(0.0f, t);
        plot.draw->AddText(ImVec2(position.x - size.x - 6.0f, position.y - size.y * 0.5f), color, label);
    }
}

template <typename F> void draw_plot_curve(const PlotArea& plot, F&& evaluate, ImU32 color)
{
    std::array<ImVec2, plot_sample_count + 1> points{};
    for (uint32_t i = 0; i <= plot_sample_count; ++i)
    {
        const float x = float(i) / float(plot_sample_count);
        const float y = std::clamp(float(evaluate(x)), 0.0f, 1.0f);
        points[i] = plot.point(x, y);
    }

    plot.draw->PushClipRect(plot.min, plot.max, true);
    plot.draw->AddPolyline(points.data(), static_cast<int>(points.size()), color, ImDrawFlags_None, 2.0f);
    plot.draw->PopClipRect();
}

inline void draw_plot_cursor(const PlotArea& plot, float fraction, float value)
{
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    plot.draw->AddLine(plot.point(fraction, 0.0f), plot.point(fraction, 1.0f), color);
    plot.draw->AddCircleFilled(plot.point(fraction, std::clamp(value, 0.0f, 1.0f)), 3.5f, ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
}

} // namespace omega_editor::widgets

#endif
