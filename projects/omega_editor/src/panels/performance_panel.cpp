#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/panels/performance_panel.hpp>

#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/ui/visualization_colors.hpp>
#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/plot.hpp>

#include <omega_graphics/performance/gpu_memory_monitor.hpp>

#include <orenderer/renderer.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace
{

using namespace omega_editor::widgets;

constexpr float frame_budget_ms = 1000.0f / 60.0f;
constexpr float history_plot_height = 130.0f;

constexpr ImGuiTableFlags profiler_table_flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                                 ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable;
constexpr ImGuiTreeNodeFlags profiler_node_flags = ImGuiTreeNodeFlags_SpanAvailWidth;

// Visualization color
constexpr ImVec4 cpu_color = omega_editor::visualization_colors::blue;
constexpr ImVec4 gpu_color = omega_editor::visualization_colors::teal;
constexpr ImVec4 memory_usage_color = omega_editor::visualization_colors::cyan;
constexpr ImVec4 budget_reference_color = omega_editor::visualization_colors::neutral;

// Common visualization helpers
void performance_heading(const char* label)
{
    ImGui::Spacing();

    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
        ImGui::TextUnformatted(label);
    }

    ImGui::Separator();
    ImGui::Spacing();
}

void right_aligned_text(const char* text, ImGuiCol color = ImGuiCol_Text)
{
    const float available = ImGui::GetContentRegionAvail().x;
    const float text_width = ImGui::CalcTextSize(text).x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available - text_width));

    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(color));
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

void render_utilization_bar(double fraction, ImU32 color, float height = 6.0f)
{
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);

    ImGui::Dummy(ImVec2(width, height));

    if (!ImGui::IsItemVisible())
        return;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const float rounding = height * 0.5f;

    draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), rounding);

    const float fill_width = width * static_cast<float>(std::clamp(fraction, 0.0, 1.0));

    if (fill_width > 0.0f)
    {
        draw->AddRectFilled(min, ImVec2(min.x + fill_width, max.y), color, std::min(rounding, fill_width * 0.5f));
    }
}

void render_metric_card(const char* id, const char* label, const char* value, const char* unit, const char* description,
                        const ImVec4& series_color, std::optional<double> fraction = std::nullopt)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float font_size = ImGui::GetFontSize();
    const float height =
        ImGui::GetTextLineHeightWithSpacing() * 3.0f + font_size * 0.65f + style.WindowPadding.y * 2.0f + 12.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, style.FrameRounding);

    if (ImGui::BeginChild(id, ImVec2(0.0f, height), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        {
            const omega_editor::fonts::ScopedFont font(omega_editor::fonts::medium());
            ImGui::TextDisabled("%s", label);
        }

        ImGui::BeginGroup();

        ImGui::PushFont(omega_editor::fonts::semibold(), font_size * 1.45f);
        ImGui::TextUnformatted(value);
        ImGui::PopFont();

        if (unit && *unit)
        {
            ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
            ImGui::TextDisabled("%s", unit);
        }

        ImGui::EndGroup();

        if (fraction)
        {
            const ImVec4 color = *fraction > 1.0 ? omega_editor::semantic_colors::error : series_color;

            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
            render_utilization_bar(*fraction, ImGui::GetColorU32(color), 4.0f);
            ImGui::PopStyleColor();

            ImGui::SetItemTooltip("%.1f%% of the 60 FPS frame budget", *fraction * 100.0);
        }
        else
        {
            ImGui::Dummy(ImVec2(0.0f, 4.0f));
        }

        ImGui::TextDisabled("%s", description);
        ImGui::SetItemTooltip("%s", description);
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void render_time_cell(double time_ms, double reference_ms, bool executed = true, ImU32 bar_color = 0)
{
    const double fraction = reference_ms > 0.0 ? time_ms / reference_ms : 0.0;

    char value[32]{};
    std::snprintf(value, sizeof(value), "%.3f", time_ms);

    ImGui::BeginGroup();

    right_aligned_text(value, executed ? ImGuiCol_Text : ImGuiCol_TextDisabled);

    if (bar_color == 0)
        bar_color = omega_editor::visualization_colors::u32(cpu_color);

    render_utilization_bar(executed ? fraction : 0.0, bar_color, 3.0f);

    ImGui::EndGroup();

    if (!executed)
    {
        ImGui::SetItemTooltip("Not executed in this frame.");
    }
    else if (reference_ms > 0.0)
    {
        ImGui::SetItemTooltip("%.6f ms | %.3f%% of reference time", time_ms, fraction * 100.0);
    }
    else
    {
        ImGui::SetItemTooltip("%.6f ms", time_ms);
    }
}

void draw_dashed_line(ImDrawList& draw, ImVec2 from, ImVec2 to, ImU32 color, float dash_length = 5.0f,
                      float gap_length = 4.0f, float thickness = 1.0f, float offset = 0.0f)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float length = std::sqrt(dx * dx + dy * dy);

    if (length <= 0.0f || dash_length <= 0.0f || gap_length < 0.0f)
    {
        return;
    }

    const float nx = dx / length;
    const float ny = dy / length;

    const float period = dash_length + gap_length;
    const float phase = std::fmod(std::max(0.0f, offset), period);

    for (float distance = -phase; distance < length; distance += period)
    {
        const float start = std::max(0.0f, distance);
        const float end = std::min(distance + dash_length, length);

        if (end <= start)
            continue;

        draw.AddLine(ImVec2(from.x + nx * start, from.y + ny * start), ImVec2(from.x + nx * end, from.y + ny * end),
                     color, thickness);
    }
}

void fill_plot_segment(const PlotArea& plot, const ImVec2& previous, const ImVec2& current, ImU32 color)
{
    // Avoid antialiasing internal edges between adjacent fill segments
    const ImDrawListFlags flags = plot.draw->Flags;
    plot.draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    plot.draw->AddQuadFilled(previous, current, ImVec2(current.x, plot.max.y), ImVec2(previous.x, plot.max.y), color);
    plot.draw->Flags = flags;
}

void render_plot_legend(const char* label, ImU32 color, bool dashed = false)
{
    const float size = ImGui::GetTextLineHeight();
    ImGui::Dummy(ImVec2(size, size));

    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float y = (min.y + max.y) * 0.5f;

        if (dashed)
            draw_dashed_line(*draw, ImVec2(min.x, y), ImVec2(max.x, y), color, 4.0f, 3.0f);
        else
            draw->AddLine(ImVec2(min.x, y), ImVec2(max.x, y), color, 2.0f);
    }

    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::TextDisabled("%s", label);
}

void render_history_plot(const char* id, const float* values, std::size_t count, const ImVec4& series_color)
{
    if (count == 0)
    {
        ImGui::TextDisabled("No history available.");
        return;
    }

    float maximum = 0.0f;

    for (std::size_t i = 0; i < count; ++i)
        maximum = std::max(maximum, values[i]);

    const float graph_max = std::max(frame_budget_ms * 1.15f, maximum * 1.15f);
    const float x_max = float(std::max<std::size_t>(count - 1, 1));
    const PlotArea plot = begin_plot(id, history_plot_height);

    const ImU32 curve_color = omega_editor::visualization_colors::u32(series_color);
    const ImU32 fill_color = omega_editor::visualization_colors::u32(series_color, 0.14f);
    const ImU32 budget_color = omega_editor::visualization_colors::u32(budget_reference_color, 0.85f);

    const auto sample_point = [&](std::size_t index)
    {
        return plot.point(float(index) / x_max, std::clamp(values[index] / graph_max, 0.0f, 1.0f));
    };

    plot.draw->PushClipRect(plot.min, plot.max, true);

    for (std::size_t i = 1; i < count; ++i)
        fill_plot_segment(plot, sample_point(i - 1), sample_point(i), fill_color);

    const float budget_fraction = frame_budget_ms / graph_max;
    draw_dashed_line(*plot.draw, plot.point(0.0f, budget_fraction), plot.point(1.0f, budget_fraction), budget_color);

    // Connect actual samples without smoothing or synthesizing measurements
    for (std::size_t i = 1; i < count; ++i)
        plot.draw->AddLine(sample_point(i - 1), sample_point(i), curve_color, 1.8f);

    plot.draw->AddCircleFilled(sample_point(count - 1), 2.5f, curve_color);
    plot.draw->PopClipRect();

    draw_plot_axes(plot, 0.0f, x_max, 0.0f, graph_max);

    if (plot.hovered)
    {
        const float fraction = std::clamp(plot.mouse_fraction(), 0.0f, 1.0f);
        const std::size_t index = std::min(static_cast<std::size_t>(std::lround(fraction * x_max)), count - 1);
        const float x = float(index) / x_max;
        const float y = std::clamp(values[index] / graph_max, 0.0f, 1.0f);

        draw_plot_cursor(plot, x, y, curve_color);

        ImGui::BeginTooltip();
        {
            const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
            ImGui::Text("%.3f ms", values[index]);
        }
        ImGui::Separator();
        ImGui::TextDisabled("Sample %zu / %zu", index + 1, count);
        ImGui::TextDisabled("Age: %zu samples", count - index - 1);
        ImGui::EndTooltip();
    }

    render_plot_legend("Duration", curve_color);
    render_plot_legend("60 FPS budget (16.67 ms)", budget_color, true);
    ImGui::TextDisabled("%zu samples | milliseconds", count);
}

// CPU profiling
using CpuChildren = std::vector<std::vector<omega::CpuScopeId>>;

void render_cpu_scope(omega::CpuScopeId id, const std::vector<omega::CpuMetric>& scopes, const CpuChildren& children,
                      double frame_ms)
{
    const auto& scope = scopes[id];
    const bool has_children = !children[id].empty();

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::PushID(static_cast<int>(id));

    ImGuiTreeNodeFlags flags = profiler_node_flags;

    if (!has_children)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    else if (scope.parent == omega::invalid_cpu_scope)
        flags |= ImGuiTreeNodeFlags_DefaultOpen;

    bool opened = false;

    {
        const omega_editor::fonts::ScopedFont font(has_children ? omega_editor::fonts::medium()
                                                                : omega_editor::fonts::regular());
        opened = ImGui::TreeNodeEx("##Scope", flags, "%.*s", static_cast<int>(scope.name.size()), scope.name.data());
    }

    ImGui::SetItemTooltip("%.*s", static_cast<int>(scope.name.size()), scope.name.data());

    ImGui::TableSetColumnIndex(1);
    render_time_cell(scope.elapsed_ms, frame_ms);

    ImGui::TableSetColumnIndex(2);
    char self_time[32]{};
    std::snprintf(self_time, sizeof(self_time), "%.3f", scope.self_ms);
    right_aligned_text(self_time, ImGuiCol_TextDisabled);

    if (opened && has_children)
    {
        for (const auto child : children[id])
            render_cpu_scope(child, scopes, children, frame_ms);

        ImGui::TreePop();
    }

    ImGui::PopID();
}

// GPU profiling
void render_gpu_node(const orendergraph::RenderGraphNodeTiming& node, double accumulated_ms, ImU32 feature_color)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::PushID(static_cast<int>(node.node_index));

    const bool skipped = !node.executed;
    if (skipped)
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

    ImGui::TreeNodeEx("##Node", profiler_node_flags | ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen,
                      "%s", node.name.c_str());

    if (skipped)
        ImGui::PopStyleColor();

    if (node.executed)
    {
        ImGui::SetItemTooltip("%s\nBegin: %.3f ms\nEnd: %.3f ms\nDuration: %.3f ms", node.name.c_str(), node.begin_ms,
                              node.end_ms, node.gpu_time_ms);
    }
    else
    {
        ImGui::SetItemTooltip("%s\nNot executed in this frame", node.name.c_str());
    }

    ImGui::TableSetColumnIndex(1);
    render_time_cell(node.gpu_time_ms, accumulated_ms, node.executed, feature_color);
    ImGui::PopID();
}

void render_gpu_group(const char* name, double time_ms, const std::vector<uint32_t>& indices,
                      const std::vector<orendergraph::RenderGraphNodeTiming>& nodes, double accumulated_ms,
                      ImU32 feature_color)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);

    ImGuiTreeNodeFlags flags = profiler_node_flags;
    const bool has_children = !indices.empty();

    if (!has_children)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    bool opened = false;
    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::medium());
        opened = ImGui::TreeNodeEx("##Group", flags, "%s", name);
    }

    ImGui::SetItemTooltip("%s\n%zu nodes\nAccumulated node time: %.3f ms", name, indices.size(), time_ms);

    ImGui::TableSetColumnIndex(1);
    render_time_cell(time_ms, accumulated_ms, true, feature_color);

    if (opened && has_children)
    {
        for (uint32_t index : indices)
        {
            if (index < nodes.size())
                render_gpu_node(nodes[index], accumulated_ms, feature_color);
        }

        ImGui::TreePop();
    }
}

// GPU execution timeline
constexpr float timeline_min_zoom = 1.0f;
constexpr float timeline_max_zoom = 32.0f;

ImU32 timeline_feature_color(std::size_t feature_index)
{
    return omega_editor::visualization_colors::u32(omega_editor::visualization_colors::category(feature_index));
}

std::vector<std::size_t> make_timeline_feature_indices(const orenderer::RenderPipelineTimings& timings)
{
    const std::size_t unassigned = timings.features.size();
    std::vector<std::size_t> indices(timings.graph.nodes.size(), unassigned);

    for (std::size_t i = 0; i < timings.features.size(); ++i)
    {
        for (uint32_t node_index : timings.features[i].node_indices)
        {
            if (node_index < indices.size())
                indices[node_index] = i;
        }
    }

    return indices;
}

std::string timeline_feature_name(const orenderer::RenderPipelineTimings& timings, std::size_t feature_index)
{
    if (feature_index >= timings.features.size())
        return "Other Graph Nodes";

    const auto& feature = timings.features[feature_index];
    if (!feature.name.empty())
        return feature.name;

    return "Feature " + std::to_string(feature.feature_index + 1);
}

void render_timeline_node_tooltip(const orendergraph::RenderGraphNodeTiming& node, const std::string& feature_name)
{
    ImGui::BeginTooltip();
    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
        ImGui::TextUnformatted(node.name.c_str());
    }
    ImGui::TextDisabled("%s", feature_name.c_str());
    ImGui::Separator();

    if (!node.executed)
    {
        ImGui::TextDisabled("Not executed in this frame");
        ImGui::Text("Duration: 0.000 ms");
    }
    else
    {
        ImGui::Text("Begin:    %.3f ms", node.begin_ms);
        ImGui::Text("End:      %.3f ms", node.end_ms);
        ImGui::Text("Duration: %.3f ms", node.gpu_time_ms);
    }

    ImGui::EndTooltip();
}

// Memory
constexpr double bytes_per_kib = 1024.0;
constexpr double bytes_per_mib = 1024.0 * bytes_per_kib;
constexpr double bytes_per_gib = 1024.0 * bytes_per_mib;

std::string format_memory(uint64_t bytes)
{
    char buffer[64]{};

    if (bytes >= bytes_per_gib)
        std::snprintf(buffer, sizeof(buffer), "%.2f GiB", double(bytes) / bytes_per_gib);
    else if (bytes >= bytes_per_mib)
        std::snprintf(buffer, sizeof(buffer), "%.2f MiB", double(bytes) / bytes_per_mib);
    else if (bytes >= bytes_per_kib)
        std::snprintf(buffer, sizeof(buffer), "%.2f KiB", double(bytes) / bytes_per_kib);
    else
        std::snprintf(buffer, sizeof(buffer), "%llu B", static_cast<unsigned long long>(bytes));

    return buffer;
}

void memory_text(uint64_t bytes)
{
    ImGui::TextUnformatted(format_memory(bytes).c_str());
    ImGui::SetItemTooltip("%llu bytes", static_cast<unsigned long long>(bytes));
}

void render_memory_bar(uint64_t usage, uint64_t budget, const char* limit_label = "budget")
{
    if (budget == 0)
    {
        {
            const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
            ImGui::TextUnformatted(format_memory(usage).c_str());
        }
        ImGui::TextDisabled("%s unavailable.", limit_label);
        return;
    }

    const double fraction = double(usage) / double(budget);
    const ImVec4 color = omega_editor::visualization_colors::memory_utilization(fraction);

    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
        ImGui::TextUnformatted(format_memory(usage).c_str());
    }

    const std::string limit_text = "/ " + format_memory(budget);
    const ImGuiStyle& style = ImGui::GetStyle();
    const float limit_width = ImGui::CalcTextSize(limit_text.c_str()).x;
    const float remaining_width = ImGui::GetContentRegionAvail().x - ImGui::GetItemRectSize().x;

    if (remaining_width >= limit_width + style.ItemSpacing.x)
        ImGui::SameLine();

    ImGui::TextDisabled("%s", limit_text.c_str());

    render_utilization_bar(fraction, ImGui::GetColorU32(color), 7.0f);
    ImGui::SetItemTooltip("Usage: %s\n%s: %s", format_memory(usage).c_str(), limit_label,
                          format_memory(budget).c_str());

    ImGui::TextColored(color, "%.1f%% of %s", fraction * 100.0, limit_label);

    if (usage > budget)
    {
        ImGui::TextColored(omega_editor::semantic_colors::error, "%s over %s", format_memory(usage - budget).c_str(),
                           limit_label);
    }

    ImGui::Spacing();
}

template <typename THistory, typename TUsageAt, typename TBudgetAt>
void render_memory_history(const char* id, const THistory& history, TUsageAt usage_at, TBudgetAt budget_at,
                           bool show_budget)
{
    if (history.empty())
    {
        ImGui::TextDisabled("No memory history available.");
        return;
    }

    double maximum = 0.0;
    bool has_data = false;

    for (const auto& sample : history)
    {
        if (const auto usage = usage_at(sample))
        {
            maximum = std::max(maximum, double(*usage));
            has_data = true;
        }

        if (show_budget)
        {
            if (const auto budget = budget_at(sample))
                maximum = std::max(maximum, double(*budget));
        }
    }

    if (!has_data)
    {
        ImGui::TextDisabled("Memory measurements unavailable.");
        return;
    }

    const double graph_max = std::max(bytes_per_mib, maximum * 1.1);
    const float x_max = float(std::max<std::size_t>(history.size() - 1, 1));
    const PlotArea plot = begin_plot(id, 140.0f);

    const ImU32 usage_color = omega_editor::visualization_colors::u32(memory_usage_color);
    const ImU32 budget_color = omega_editor::visualization_colors::u32(budget_reference_color);
    const ImU32 fill_color = omega_editor::visualization_colors::u32(memory_usage_color, 0.14f);

    const auto point = [&](std::size_t index, uint64_t bytes)
    {
        return plot.point(float(index) / x_max, float(double(bytes) / graph_max));
    };

    const auto draw_series = [&](const auto& value_at, ImU32 color, bool dashed = false)
    {
        float distance_offset = 0.0f;

        for (std::size_t i = 0; i < history.size(); ++i)
        {
            const auto current = value_at(history[i]);

            if (!current)
            {
                distance_offset = 0.0f;
                continue;
            }

            if (i > 0)
            {
                const auto previous = value_at(history[i - 1]);

                if (previous)
                {
                    const ImVec2 from = point(i - 1, *previous);
                    const ImVec2 to = point(i, *current);

                    if (dashed)
                    {
                        draw_dashed_line(*plot.draw, from, to, color, 5.0f, 4.0f, 1.5f, distance_offset);
                        distance_offset += std::hypot(to.x - from.x, to.y - from.y);
                    }
                    else
                    {
                        plot.draw->AddLine(from, to, color, 1.5f);
                    }

                    continue;
                }
            }

            distance_offset = 0.0f;

            plot.draw->AddCircleFilled(point(i, *current), 2.0f, color);
        }
    };

    plot.draw->PushClipRect(plot.min, plot.max, true);

    // Only fill contiguous, available measurements
    for (std::size_t i = 1; i < history.size(); ++i)
    {
        const auto previous = usage_at(history[i - 1]);
        const auto current = usage_at(history[i]);

        if (previous && current)
            fill_plot_segment(plot, point(i - 1, *previous), point(i, *current), fill_color);
    }

    if (show_budget)
        draw_series(budget_at, budget_color, true);

    draw_series(usage_at, usage_color);

    if (const auto latest = usage_at(history[history.size() - 1]))
        plot.draw->AddCircleFilled(point(history.size() - 1, *latest), 2.5f, usage_color);

    plot.draw->PopClipRect();

    draw_plot_axes(plot, 0.0f, x_max, 0.0f, float(graph_max / bytes_per_gib));

    if (plot.hovered)
    {
        const float fraction = std::clamp(plot.mouse_fraction(), 0.0f, 1.0f);
        const std::size_t index = std::min(static_cast<std::size_t>(std::lround(fraction * x_max)), history.size() - 1);
        const auto& sample = history[index];
        const auto usage = usage_at(sample);

        if (usage)
        {
            draw_plot_cursor(plot, float(index) / x_max, float(double(*usage) / graph_max), usage_color);
        }

        ImGui::BeginTooltip();
        if (usage)
        {
            const omega_editor::fonts::ScopedFont font(omega_editor::fonts::semibold());
            ImGui::Text("Usage: %s", format_memory(*usage).c_str());
        }
        else
        {
            ImGui::TextDisabled("Usage unavailable");
        }

        if (show_budget)
        {
            if (const auto budget = budget_at(sample))
                ImGui::Text("Budget: %s", format_memory(*budget).c_str());
        }

        ImGui::Separator();
        ImGui::TextDisabled("Sample %zu / %zu", index + 1, history.size());
        ImGui::EndTooltip();
    }

    render_plot_legend("Usage", usage_color);

    if (show_budget)
        render_plot_legend("Budget", budget_color, true);

    ImGui::TextDisabled("%zu samples | GiB", history.size());
}

} // namespace

namespace omega_editor
{

PerformancePanel::PerformancePanel(const omega::PerformanceSystem& performance, const orenderer::Renderer& renderer,
                                   const omega::GpuMemoryMonitor& gpu_memory_monitor,
                                   const omega::GraphicsAssetSystem& assets)
    : m_performance(performance), m_renderer(renderer), m_gpu_memory_monitor(gpu_memory_monitor), m_assets(assets)
{
}

const char* PerformancePanel::title() const
{
    return "Performance";
}

void PerformancePanel::render()
{
    const auto* pipeline = m_renderer.active_pipeline();
    const auto* timings = pipeline && pipeline->timings() ? &*pipeline->timings() : nullptr;

    update_gpu_history(timings);

    ImGui::PushID(this);
    render_overview(timings);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTabBar("##PerformanceTabs"))
    {
        const auto render_tab = [](const char* title, auto&& render_content)
        {
            bool opened = false;
            {
                const fonts::ScopedFont font(fonts::medium());
                opened = ImGui::BeginTabItem(title);
            }

            if (opened)
            {
                ImGui::Spacing();
                render_content();
                ImGui::EndTabItem();
            }
        };

        render_tab("Frame",
                   [&]()
                   {
                       render_frame_history();
                       render_frame_metrics();
                   });

        render_tab("CPU", [&]() { render_cpu_metrics(); });
        render_tab("GPU", [&]() { render_gpu_metrics(timings); });
        render_tab("Memory", [&]() { render_memory_metrics(); });

        ImGui::EndTabBar();
    }

    ImGui::PopID();
}

void PerformancePanel::render_overview(const orenderer::RenderPipelineTimings* timings)
{
    const auto& metrics = m_performance.metrics();

    char fps[32]{};
    char frame_description[64]{};
    std::snprintf(fps, sizeof(fps), "%.1f", metrics.frame.fps);
    std::snprintf(frame_description, sizeof(frame_description), "%.2f ms frame", metrics.cpu.frame_ms);

    char gpu_time[32]{};
    char gpu_description[64]{};
    std::optional<double> gpu_fraction;

    if (timings)
    {
        std::snprintf(gpu_time, sizeof(gpu_time), "%.2f", timings->gpu_time_ms);
        std::snprintf(gpu_description, sizeof(gpu_description), "Frame %llu",
                      static_cast<unsigned long long>(timings->frame_index));
        gpu_fraction = timings->gpu_time_ms / frame_budget_ms;
    }
    else
    {
        std::snprintf(gpu_time, sizeof(gpu_time), "--");
        std::snprintf(gpu_description, sizeof(gpu_description), "No timing data");
    }

    const auto render_frame_card = [&]()
    {
        render_metric_card("FrameRateCard", "Frame Rate", fps, "FPS", frame_description, cpu_color,
                           metrics.cpu.frame_ms / frame_budget_ms);
    };

    const auto render_gpu_card = [&]()
    {
        render_metric_card("GpuPipelineCard", "GPU Pipeline", gpu_time, "ms", gpu_description, gpu_color, gpu_fraction);
    };

    const bool narrow = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 22.0f;

    if (narrow)
    {
        render_frame_card();
        render_gpu_card();
    }
    else if (ImGui::BeginTable("PerformanceOverview", 2,
                               ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings))
    {
        ImGui::TableNextColumn();
        render_frame_card();
        ImGui::TableNextColumn();
        render_gpu_card();
        ImGui::EndTable();
    }
}

void PerformancePanel::render_frame_metrics()
{
    const auto& metrics = m_performance.metrics();

    performance_heading("Frame Statistics");

    if (begin_properties("FrameStatistics"))
    {
        property("Frame Rate");
        ImGui::Text("%.2f FPS", metrics.frame.fps);

        property("Frame Time");
        ImGui::Text("%.3f ms", metrics.cpu.frame_ms);

        property("Average");
        ImGui::Text("%.3f ms", metrics.frame.average_ms);

        property("Minimum");
        ImGui::Text("%.3f ms", metrics.frame.minimum_ms);

        property("Maximum");
        ImGui::Text("%.3f ms", metrics.frame.maximum_ms);

        ImGui::EndTable();
    }

    performance_heading("Frame Budget");

    const double frame_ms = metrics.cpu.frame_ms;
    const double fraction = std::max(0.0, frame_ms / frame_budget_ms);
    const ImU32 color =
        omega_editor::visualization_colors::u32(fraction > 1.0 ? omega_editor::semantic_colors::error : cpu_color);

    {
        const fonts::ScopedFont font(fonts::semibold());
        ImGui::Text("%.2f ms", frame_ms);
    }

    ImGui::SameLine();
    ImGui::TextDisabled("/ %.2f ms", frame_budget_ms);

    render_utilization_bar(fraction, color, 7.0f);
    ImGui::SetItemTooltip("%.3f ms of %.3f ms", frame_ms, frame_budget_ms);
    ImGui::TextDisabled("%.1f%% of 60 FPS budget", fraction * 100.0);

    if (fraction > 1.0)
    {
        ImGui::TextColored(omega_editor::semantic_colors::error, "%.2f ms over budget", frame_ms - frame_budget_ms);
    }
}

void PerformancePanel::render_frame_history()
{
    performance_heading("Frame Time History");

    const std::size_t count = std::min(m_performance.frame_history_size(), m_frame_history.size());

    for (std::size_t i = 0; i < count; ++i)
        m_frame_history[i] = static_cast<float>(m_performance.frame_history_at(i));

    render_history_plot("##FrameHistory", m_frame_history.data(), count, cpu_color);
}

void PerformancePanel::render_cpu_metrics()
{
    const auto& metrics = m_performance.metrics();
    const auto& scopes = metrics.cpu.scopes;

    performance_heading("CPU Execution");

    if (begin_properties("CpuStatistics"))
    {
        property("Frame Time");
        ImGui::Text("%.3f ms", metrics.cpu.frame_ms);

        property("Profiled Scopes");
        ImGui::Text("%zu", scopes.size());

        ImGui::EndTable();
    }

    if (scopes.empty())
    {
        ImGui::TextDisabled("No CPU profiling data.");
        return;
    }

    // Construct the hierarchy once
    CpuChildren children(scopes.size());
    std::vector<omega::CpuScopeId> roots;

    for (std::size_t i = 0; i < scopes.size(); ++i)
    {
        const auto id = static_cast<omega::CpuScopeId>(i);
        const auto parent = scopes[i].parent;

        if (parent == omega::invalid_cpu_scope || static_cast<std::size_t>(parent) >= scopes.size())
        {
            roots.push_back(id);
            continue;
        }

        children[parent].push_back(id);
    }

    performance_heading("Scope Hierarchy");

    // Leave space for the scope names when the panel is narrow
    const float time_width = std::min(ImGui::GetFontSize() * 6.0f, ImGui::GetContentRegionAvail().x * 0.25f);

    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(style.CellPadding.x, 4.0f));

    if (ImGui::BeginTable("##CpuProfiler", 3, profiler_table_flags))
    {
        ImGui::TableSetupColumn("Scope", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Total (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);
        ImGui::TableSetupColumn("Self (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);

        {
            const fonts::ScopedFont font(fonts::medium());
            ImGui::TableHeadersRow();
        }

        for (const auto root : roots)
            render_cpu_scope(root, scopes, children, metrics.cpu.frame_ms);

        ImGui::EndTable();
    }

    ImGui::PopStyleVar();
}

void PerformancePanel::update_gpu_history(const orenderer::RenderPipelineTimings* timings)
{
    if (!timings)
    {
        m_gpu_history_size = 0;
        m_gpu_pipeline_index.reset();
        m_last_gpu_frame_index.reset();
        m_timeline_selected_node.reset();
        return;
    }

    const std::size_t pipeline_index = m_renderer.active_pipeline_index();

    // Do not mix measurements from different pipelines
    if (!m_gpu_pipeline_index || *m_gpu_pipeline_index != pipeline_index)
    {
        m_gpu_pipeline_index = pipeline_index;
        m_gpu_history_size = 0;
        m_last_gpu_frame_index.reset();
        m_timeline_zoom = 1.0f;
        m_timeline_offset = 0.0f;
        m_timeline_selected_node.reset();
    }

    // Only append newly observed completed frames
    if (m_last_gpu_frame_index && timings->frame_index == *m_last_gpu_frame_index)
        return;

    m_last_gpu_frame_index = timings->frame_index;
    const float value = static_cast<float>(timings->gpu_time_ms);

    if (m_gpu_history_size < m_gpu_history.size())
    {
        m_gpu_history[m_gpu_history_size++] = value;
    }
    else if (!m_gpu_history.empty())
    {
        std::move(m_gpu_history.begin() + 1, m_gpu_history.end(), m_gpu_history.begin());
        m_gpu_history.back() = value;
    }
}

void PerformancePanel::render_gpu_history()
{
    performance_heading("Pipeline Time History");
    render_history_plot("##GpuHistory", m_gpu_history.data(), m_gpu_history_size, gpu_color);
}

void PerformancePanel::render_gpu_timeline(const orenderer::RenderPipelineTimings& timings)
{
    ImGui::PushID("GpuTimeline");
    performance_heading("Execution Timeline");

    const auto& nodes = timings.graph.nodes;
    const std::size_t executed_count = static_cast<std::size_t>(
        std::count_if(nodes.begin(), nodes.end(), [](const auto& node) { return node.executed; }));

    if (begin_properties("TimelineStatistics"))
    {
        property("Pipeline Duration");
        ImGui::Text("%.3f ms", timings.gpu_time_ms);

        property("Executed Nodes");
        ImGui::Text("%zu / %zu", executed_count, nodes.size());

        property("Skipped Nodes");
        ImGui::Text("%zu", nodes.size() - executed_count);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    if (nodes.empty())
    {
        ImGui::TextDisabled("No render graph nodes.");
        ImGui::PopID();
        return;
    }

    // Timeline controls
    ImGui::Checkbox("Hide Skipped", &m_timeline_hide_skipped);
    ImGui::SameLine();

    if (ImGui::Button("Fit"))
    {
        m_timeline_zoom = 1.0f;
        m_timeline_offset = 0.0f;
    }

    if (begin_properties("TimelineControls"))
    {
        property("Zoom");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat("##TimelineZoom", &m_timeline_zoom, timeline_min_zoom, timeline_max_zoom, "%.1fx",
                           ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndTable();
    }

    // Keep a non-zero range even if the measured duration is zero
    const double duration = std::max(timings.gpu_time_ms, 0.001);
    const double visible_duration = duration / double(m_timeline_zoom);
    const double max_offset = std::max(0.0, duration - visible_duration);

    if (begin_properties("TimelineOffset"))
    {
        property("Offset");
        float offset_ms = float(double(m_timeline_offset) * max_offset);

        ImGui::BeginDisabled(max_offset <= 0.0);
        ImGui::SetNextItemWidth(-1.0f);

        if (ImGui::SliderFloat("##TimelineOffset", &offset_ms, 0.0f, float(max_offset), "%.3f ms",
                               ImGuiSliderFlags_AlwaysClamp))
        {
            m_timeline_offset = max_offset > 0.0 ? float(double(offset_ms) / max_offset) : 0.0f;
        }

        ImGui::EndDisabled();
        ImGui::EndTable();
    }

    m_timeline_offset = std::clamp(m_timeline_offset, 0.0f, 1.0f);
    const double visible_begin = double(m_timeline_offset) * max_offset;
    const double visible_end = visible_begin + visible_duration;
    const auto feature_indices = make_timeline_feature_indices(timings);

    // Determine the visible rows
    std::vector<std::size_t> visible_nodes;
    visible_nodes.reserve(nodes.size());

    for (std::size_t i = 0; i < nodes.size(); ++i)
    {
        if (m_timeline_hide_skipped && !nodes[i].executed)
            continue;

        visible_nodes.push_back(i);
    }

    if (visible_nodes.empty())
    {
        ImGui::TextDisabled("No executed nodes in this frame.");
        ImGui::PopID();
        return;
    }

    ImGui::Spacing();

    // Timeline dimensions
    const float width = ImGui::GetContentRegionAvail().x;
    const float font_size = ImGui::GetFontSize();

    if (width < font_size * 8.0f)
    {
        ImGui::TextDisabled("Expand the panel to view the timeline.");
        ImGui::PopID();
        return;
    }

    const float label_width = std::min(width * 0.42f, font_size * 18.0f);
    const float header_height = ImGui::GetFrameHeight() + 4.0f;
    const float row_height = ImGui::GetFrameHeight() + 4.0f;
    const float height = header_height + row_height * float(visible_nodes.size());
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + width, origin.y + height);
    const float timeline_left = origin.x + label_width;
    const float timeline_right = end.x - 6.0f;
    const float timeline_width = timeline_right - timeline_left;
    const float rows_top = origin.y + header_height;

    const auto time_to_x = [&](double time_ms)
    {
        const double fraction = (time_ms - visible_begin) / visible_duration;
        return timeline_left + float(fraction) * timeline_width;
    };

    // Register the complete timeline as an interactive widget
    ImGui::InvisibleButton("##ExecutionTimeline", ImVec2(width, height));

    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    const ImVec2 mouse = ImGui::GetMousePos();

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 background = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 border_color = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 grid_color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.25f);
    const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 disabled_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const float rounding = ImGui::GetStyle().FrameRounding;

    draw->PushClipRect(origin, end, true);

    draw->AddRectFilled(origin, end, background, rounding);
    draw->AddRectFilled(origin, ImVec2(end.x, rows_top), ImGui::GetColorU32(ImGuiCol_TableHeaderBg), rounding,
                        ImDrawFlags_RoundCornersTop);

    // Time axis. Skip labels that would overlap at narrow widths
    const int tick_count = std::clamp(static_cast<int>(timeline_width / (font_size * 5.0f)), 1, 10);
    const float header_text_y = origin.y + (header_height - font_size) * 0.5f;
    const double tick_interval = visible_duration / double(tick_count);
    const int precision = std::clamp(static_cast<int>(std::ceil(-std::log10(std::max(tick_interval, 0.000001)))), 2, 6);

    std::vector<float> tick_positions;
    tick_positions.reserve(static_cast<std::size_t>(tick_count + 1));

    {
        const fonts::ScopedFont font(fonts::medium());

        draw->PushClipRect(origin, ImVec2(timeline_left - 3.0f, rows_top), true);
        draw->AddText(ImVec2(origin.x + 8.0f, header_text_y), disabled_color, "Graph Node");
        draw->PopClipRect();

        float previous_label_end = timeline_left - 6.0f;

        for (int tick = 0; tick <= tick_count; ++tick)
        {
            const double fraction = double(tick) / double(tick_count);
            const double time = visible_begin + visible_duration * fraction;
            const float x = time_to_x(time);
            tick_positions.push_back(x);

            draw->AddLine(ImVec2(x, rows_top - 3.0f), ImVec2(x, rows_top), grid_color);

            char label[32]{};
            std::snprintf(label, sizeof(label), "%.*f", precision, time);
            const ImVec2 label_size = ImGui::CalcTextSize(label);

            if (label_size.x > timeline_width)
                continue;

            const float label_x = std::clamp(x - label_size.x * 0.5f, timeline_left, timeline_right - label_size.x);

            if (label_x < previous_label_end + 6.0f)
                continue;

            draw->AddText(ImVec2(label_x, header_text_y), disabled_color, label);
            previous_label_end = label_x + label_size.x;
        }
    }

    std::optional<std::size_t> hovered_node;

    // Render node rows
    for (std::size_t row = 0; row < visible_nodes.size(); ++row)
    {
        const std::size_t index = visible_nodes[row];
        const auto& node = nodes[index];
        const std::size_t feature_index = feature_indices[index];
        const ImU32 feature_color = feature_index < timings.features.size()
                                        ? timeline_feature_color(timings.features[feature_index].feature_index)
                                        : disabled_color;

        const float y = rows_top + float(row) * row_height;
        const ImVec2 row_min(origin.x, y);
        const ImVec2 row_max(end.x, y + row_height);
        const bool row_hovered = hovered && ImGui::IsMouseHoveringRect(row_min, row_max);

        if (row_hovered)
        {
            hovered_node = index;
            if (clicked)
                m_timeline_selected_node = node.node_index;
        }

        const bool selected = m_timeline_selected_node && *m_timeline_selected_node == node.node_index;

        // Avoid drawing off-screen rows in long render graphs
        if (!ImGui::IsRectVisible(row_min, row_max))
            continue;

        if (row % 2 != 0)
        {
            draw->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImGuiCol_TableRowBgAlt));
        }

        if (selected)
        {
            draw->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImGuiCol_Header));
            draw->AddRectFilled(ImVec2(row_min.x, row_min.y + 3.0f), ImVec2(row_min.x + 3.0f, row_max.y - 3.0f),
                                ImGui::GetColorU32(ImGuiCol_CheckMark), 1.5f);
        }
        else if (row_hovered)
        {
            draw->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImGuiCol_HeaderHovered, 0.35f));
        }

        // Keep the grid visible above alternating and selected backgrounds
        for (float x : tick_positions)
            draw->AddLine(ImVec2(x, row_min.y), ImVec2(x, row_max.y), grid_color);

        const float text_y = y + (row_height - font_size) * 0.5f;

        // Node label and feature color marker
        draw->PushClipRect(row_min, ImVec2(timeline_left - 3.0f, row_max.y), true);

        constexpr float marker_size = 6.0f;
        const float marker_y = y + (row_height - marker_size) * 0.5f;

        draw->AddRectFilled(ImVec2(origin.x + 8.0f, marker_y),
                            ImVec2(origin.x + 8.0f + marker_size, marker_y + marker_size),
                            node.executed ? feature_color : disabled_color, 1.5f);

        {
            const fonts::ScopedFont font(selected ? fonts::medium() : fonts::regular());
            draw->AddText(ImVec2(origin.x + 20.0f, text_y), node.executed ? text_color : disabled_color,
                          node.name.c_str());
        }

        draw->PopClipRect();

        // Timestamp interval
        draw->PushClipRect(ImVec2(timeline_left, row_min.y), ImVec2(timeline_right, row_max.y), true);

        if (!node.executed)
        {
            draw->AddText(ImVec2(timeline_left + 6.0f, text_y), disabled_color, "Skipped");
        }
        else if (node.end_ms >= node.begin_ms && node.end_ms >= visible_begin && node.begin_ms <= visible_end)
        {
            constexpr float min_bar_width = 3.0f;
            const float left = std::ceil(timeline_left);
            const float right = std::floor(timeline_right);
            const float available_width = right - left;

            if (available_width > 0.0f)
            {
                const float minimum_width = std::min(min_bar_width, available_width);
                const float raw_x0 = time_to_x(std::max(node.begin_ms, visible_begin));
                const float raw_x1 = time_to_x(std::min(node.end_ms, visible_end));

                float x0 = std::round(raw_x0);
                float x1 = std::round(raw_x1);
                const float bar_width = std::clamp(x1 - x0, minimum_width, available_width);
                x0 = std::clamp(x0, left, right - bar_width);
                x1 = x0 + bar_width;

                const float bar_top = std::round(y + 4.0f);
                const float bar_bottom = std::round(row_max.y - 4.0f);
                const float bar_rounding = std::min(2.5f, bar_width * 0.5f);

                draw->AddRectFilled(ImVec2(x0, bar_top), ImVec2(x1, bar_bottom), feature_color, bar_rounding);

                if (selected || row_hovered)
                    draw->AddRect(ImVec2(x0, bar_top), ImVec2(x1, bar_bottom), text_color, bar_rounding);
            }
        }

        draw->PopClipRect();
    }

    // Outline and column separators
    draw->AddLine(ImVec2(origin.x, rows_top), ImVec2(end.x, rows_top), border_color);
    draw->AddLine(ImVec2(timeline_left, origin.y), ImVec2(timeline_left, end.y), border_color);
    draw->AddRect(origin, end, border_color, rounding);

    // Draw a cursor over the shared time axis
    if (hovered && mouse.x >= timeline_left && mouse.x <= timeline_right)
    {
        draw->AddLine(ImVec2(mouse.x, rows_top), ImVec2(mouse.x, end.y), ImGui::GetColorU32(ImGuiCol_Text, 0.45f));
    }

    draw->PopClipRect();

    if (hovered_node)
    {
        const std::size_t index = *hovered_node;
        render_timeline_node_tooltip(nodes[index], timeline_feature_name(timings, feature_indices[index]));
    }

    ImGui::TextDisabled("%.3f - %.3f ms | %zu visible nodes", visible_begin, visible_end, visible_nodes.size());

    // Selected node inspector
    if (m_timeline_selected_node)
    {
        const auto selected = std::find_if(nodes.begin(), nodes.end(), [this](const auto& node)
                                           { return node.node_index == *m_timeline_selected_node; });

        if (selected != nodes.end())
        {
            const std::size_t index = static_cast<std::size_t>(selected - nodes.begin());
            performance_heading("Selected Node");

            {
                const fonts::ScopedFont font(fonts::semibold());
                ImGui::TextWrapped("%s", selected->name.c_str());
            }

            ImGui::TextDisabled("%s", timeline_feature_name(timings, feature_indices[index]).c_str());
            ImGui::Spacing();

            if (begin_properties("SelectedNodeProperties"))
            {
                property("Status");
                if (selected->executed)
                    ImGui::TextColored(omega_editor::semantic_colors::success, "Executed");
                else
                    ImGui::TextDisabled("Skipped");

                property("Begin");
                if (selected->executed)
                    ImGui::Text("%.3f ms", selected->begin_ms);
                else
                    ImGui::TextDisabled("--");

                property("End");
                if (selected->executed)
                    ImGui::Text("%.3f ms", selected->end_ms);
                else
                    ImGui::TextDisabled("--");

                property("Duration");
                ImGui::Text("%.3f ms", selected->gpu_time_ms);

                ImGui::EndTable();
            }
        }
        else
        {
            m_timeline_selected_node.reset();
        }
    }

    ImGui::PopID();
}

void PerformancePanel::render_gpu_metrics(const orenderer::RenderPipelineTimings* timings)
{
    if (!timings)
    {
        ImGui::TextDisabled("No completed GPU profiling data.");
        return;
    }

    const auto& nodes = timings->graph.nodes;
    double accumulated_ms = 0.0;

    for (const auto& node : nodes)
        accumulated_ms += node.gpu_time_ms;

    performance_heading("Pipeline Statistics");

    if (begin_properties("GpuStatistics"))
    {
        property("Pipeline");
        ImGui::Text("%zu", m_renderer.active_pipeline_index() + 1);

        property("Completed Frame");
        ImGui::Text("%llu", static_cast<unsigned long long>(timings->frame_index));

        property("GPU Time");
        ImGui::Text("%.3f ms", timings->gpu_time_ms);
        ImGui::SetItemTooltip("Elapsed GPU time measured between the render graph's beginning and ending timestamps.");

        property("Accumulated Node Time");
        ImGui::Text("%.3f ms", accumulated_ms);
        ImGui::SetItemTooltip("Sum of all measured render graph node durations. GPU execution intervals may overlap.");

        property("Render Features");
        ImGui::Text("%zu", timings->features.size());

        property("Graph Nodes");
        ImGui::Text("%zu", nodes.size());

        ImGui::EndTable();
    }

    render_gpu_history();
    render_gpu_timeline(*timings);

    performance_heading("Render Feature Hierarchy");

    // Identify nodes that are not associated with a feature
    std::vector<bool> assigned_nodes(nodes.size(), false);

    for (const auto& feature : timings->features)
    {
        for (uint32_t index : feature.node_indices)
        {
            if (index < assigned_nodes.size())
                assigned_nodes[index] = true;
        }
    }

    std::vector<uint32_t> other_nodes;
    double other_nodes_ms = 0.0;

    for (std::size_t i = 0; i < nodes.size(); ++i)
    {
        if (assigned_nodes[i])
            continue;

        other_nodes.push_back(static_cast<uint32_t>(i));
        other_nodes_ms += nodes[i].gpu_time_ms;
    }

    const float time_width = std::min(ImGui::GetFontSize() * 7.0f, ImGui::GetContentRegionAvail().x * 0.38f);
    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(style.CellPadding.x, 4.0f));

    if (ImGui::BeginTable("##GpuProfiler", 2, profiler_table_flags))
    {
        ImGui::TableSetupColumn("Feature / Node", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("GPU (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);

        {
            const fonts::ScopedFont font(fonts::medium());
            ImGui::TableHeadersRow();
        }

        for (const auto& feature : timings->features)
        {
            ImGui::PushID(static_cast<int>(feature.feature_index));

            const std::string name =
                feature.name.empty() ? "Feature " + std::to_string(feature.feature_index + 1) : feature.name;

            render_gpu_group(name.c_str(), feature.gpu_time_ms, feature.node_indices, nodes, accumulated_ms,
                             timeline_feature_color(feature.feature_index));

            ImGui::PopID();
        }

        if (!other_nodes.empty())
        {
            ImGui::PushID("OtherGraphNodes");
            render_gpu_group("Other Graph Nodes", other_nodes_ms, other_nodes, nodes, accumulated_ms,
                             ImGui::GetColorU32(ImGuiCol_TextDisabled));
            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    ImGui::PopStyleVar();
}

void PerformancePanel::render_ram_metrics()
{
    const auto& monitor = m_performance.memory_monitor();
    const auto& memory = monitor.metrics();

    performance_heading("Process Memory");

    if (memory.process_available)
    {
        if (begin_properties("ProcessMemory"))
        {
            property("Working Set");
            memory_text(memory.working_set);
            ImGui::SetItemTooltip("Physical memory currently resident in the process working set.");

            property("Peak Working Set");
            memory_text(memory.peak_working_set);

            property("Private Committed");
            memory_text(memory.private_usage);
            ImGui::SetItemTooltip("Private committed memory, not necessarily resident in RAM.");

            ImGui::EndTable();
        }
    }
    else
    {
        ImGui::TextDisabled("Process memory information unavailable.");
    }

    performance_heading("System Memory");

    if (memory.system_available)
    {
        const uint64_t used = memory.total_physical - std::min(memory.available_physical, memory.total_physical);
        render_memory_bar(used, memory.total_physical, "capacity");

        if (begin_properties("SystemMemory"))
        {
            property("Available");
            memory_text(memory.available_physical);
            ImGui::EndTable();
        }
    }
    else
    {
        ImGui::TextDisabled("System memory information unavailable.");
    }

    performance_heading("Process RAM History");

    render_memory_history(
        "##RamHistory", monitor.history(), [](const auto& sample) { return sample.ram; },
        [](const auto&) -> std::optional<uint64_t> { return std::nullopt; }, false);
}

void PerformancePanel::render_gpu_memory_metrics()
{
    const auto& metrics = m_gpu_memory_monitor.metrics();
    const auto& local = metrics.device_local;
    const auto& non_local = metrics.non_device_local;

    performance_heading("Device-local Memory");
    render_memory_bar(local.usage, local.budget);

    if (begin_properties("DeviceLocalMemory"))
    {
        property("Capacity");
        memory_text(local.size);

        property("Remaining Budget");
        if (local.budget > 0)
            memory_text(local.budget > local.usage ? local.budget - local.usage : 0);
        else
            ImGui::TextDisabled("Unavailable");

        ImGui::EndTable();
    }

    if (non_local.size > 0)
    {
        performance_heading("Non-device-local Memory");
        render_memory_bar(non_local.usage, non_local.budget);

        if (begin_properties("NonDeviceLocalMemory"))
        {
            property("Capacity");
            memory_text(non_local.size);

            property("Remaining Budget");
            if (non_local.budget > 0)
                memory_text(non_local.budget > non_local.usage ? non_local.budget - non_local.usage : 0);
            else
                ImGui::TextDisabled("Unavailable");

            ImGui::EndTable();
        }
    }

    performance_heading("Device-local Memory History");

    render_memory_history(
        "##GpuMemoryHistory", m_gpu_memory_monitor.history(), [](const auto& sample) { return sample.device_local; },
        [](const auto& sample) { return sample.device_local_budget; }, true);

    performance_heading("Memory Heaps");

    for (const auto& heap : metrics.gpu.heaps)
    {
        ImGui::PushID(static_cast<int>(heap.index));

        bool opened = false;
        {
            const fonts::ScopedFont font(fonts::medium());
            opened = ImGui::TreeNodeEx("##MemoryHeap", section_flags, "Heap %u - %s", heap.index,
                                       heap.device_local ? "Device Local" : "Non-device Local");
        }

        if (opened)
        {
            render_memory_bar(heap.usage, heap.budget);

            if (begin_properties("HeapProperties"))
            {
                property("Capacity");
                memory_text(heap.size);

                property("Remaining Budget");
                if (heap.budget > 0)
                    memory_text(heap.budget > heap.usage ? heap.budget - heap.usage : 0);
                else
                    ImGui::TextDisabled("Unavailable");

                property("Device Local");
                ImGui::TextUnformatted(heap.device_local ? "Yes" : "No");

                ImGui::EndTable();
            }

            ImGui::TreePop();
        }

        ImGui::PopID();
    }
}

void PerformancePanel::render_asset_memory_metrics()
{
    const auto stats = m_assets.memory_stats();
    const auto& budget = m_assets.budget();

    ImGui::TextUnformatted("CPU asset memory");
    render_memory_bar(stats.cpu_payload_bytes + stats.cpu_loading_reserved_bytes, budget.cpu_bytes);
    ImGui::Spacing();
    ImGui::TextUnformatted("GPU asset memory");
    render_memory_bar(stats.mesh_page_bytes + stats.texture_bytes, budget.gpu_bytes);
    ImGui::Spacing();
    ImGui::TextUnformatted("CPU streaming memory");
    render_memory_bar(stats.cpu_streaming_bytes, budget.cpu_streaming_bytes);
    ImGui::Spacing();

    if (widgets::begin_properties("AssetMemory"))
    {
        widgets::property("CPU Payloads");
        memory_text(stats.cpu_payload_bytes);
        widgets::property("CPU Loading Reserved");
        memory_text(stats.cpu_loading_reserved_bytes);
        widgets::property("CPU Budget");
        memory_text(budget.cpu_bytes);
        widgets::property("GPU Mesh Pages");
        memory_text(stats.mesh_page_bytes);
        widgets::property("GPU Textures");
        memory_text(stats.texture_bytes);
        widgets::property("GPU Asset Budget");
        memory_text(budget.gpu_bytes);
        widgets::property("Staging Allocations");
        memory_text(stats.staging_bytes);
        ImGui::EndTable();
    }
}

void PerformancePanel::render_memory_metrics()
{
    const auto& ram = m_performance.memory_monitor().metrics();
    const auto& gpu = m_gpu_memory_monitor.metrics();

    if (begin_overview("MemoryOverview"))
    {
        overview_column(0, "Process RAM");

        if (ram.process_available)
        {
            {
                const fonts::ScopedFont font(fonts::semibold());
                memory_text(ram.working_set);
            }
            ImGui::TextDisabled("Peak: %s", format_memory(ram.peak_working_set).c_str());
        }
        else
        {
            ImGui::TextDisabled("Unavailable");
        }

        overview_column(1, "Device Local");

        {
            const fonts::ScopedFont font(fonts::semibold());
            memory_text(gpu.device_local.usage);
        }

        if (gpu.device_local.budget > 0)
            ImGui::TextDisabled("Budget: %s", format_memory(gpu.device_local.budget).c_str());
        else
            ImGui::TextDisabled("Budget unavailable");

        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::PushID("RamSection");

    if (begin_property_section("MemorySection"))
    {
        const auto header = widgets::component_header("RAM", nullptr, false, false);

        if (header.opened)
        {
            ImGui::Spacing();
            render_ram_metrics();
        }
    }

    end_property_section();
    ImGui::PopID();

    ImGui::Spacing();
    ImGui::PushID("GpuMemorySection");

    if (begin_property_section("MemorySection"))
    {
        const auto header = widgets::component_header("GPU Memory", nullptr, false, false);

        if (header.opened)
        {
            ImGui::Spacing();
            render_gpu_memory_metrics();
        }
    }

    end_property_section();
    ImGui::PopID();

    ImGui::Spacing();
    ImGui::PushID("AssetMemorySection");
    if (begin_property_section("MemorySection"))
    {
        if (widgets::component_header("Graphics Assets", nullptr, false, false).opened)
            render_asset_memory_metrics();
    }
    end_property_section();
    ImGui::PopID();
}

} // namespace omega_editor
