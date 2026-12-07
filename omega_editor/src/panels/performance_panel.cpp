#include <omega_editor/panels/performance_panel.hpp>

#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/plot.hpp>

#include <orenderer/renderer.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace
{

using namespace omega_editor::widgets;

constexpr float frame_budget_ms = 1000.0f / 60.0f;
constexpr float history_plot_height = 130.0f;

constexpr ImGuiTableFlags profiler_table_flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp;
constexpr ImGuiTreeNodeFlags profiler_node_flags = ImGuiTreeNodeFlags_SpanAvailWidth;

// Common visualization helpers

void render_time_cell(double time_ms, double reference_ms, bool executed = true)
{
    const float fraction = reference_ms > 0.0 ? static_cast<float>(std::clamp(time_ms / reference_ms, 0.0, 1.0)) : 0.0f;

    if (executed)
    {
        ImGui::Text("%.3f", time_ms);
    }
    else
    {
        ImGui::TextDisabled("%.3f", time_ms);
    }

    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive));

    // Always render the bar, even when its value is zero.
    ImGui::ProgressBar(fraction, ImVec2(-1.0f, 3.0f), "");

    ImGui::PopStyleColor();

    if (!executed)
    {
        ImGui::SetItemTooltip("Not executed in this frame.");
    }
    else if (reference_ms > 0.0)
    {
        ImGui::SetItemTooltip("%.6f ms | %.3f%% of reference time", time_ms, time_ms / reference_ms * 100.0);
    }
    else
    {
        ImGui::SetItemTooltip("%.6f ms", time_ms);
    }
}

void render_history_plot(const char* id, const float* values, std::size_t count)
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

    const ImU32 curve_color = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);

    const ImU32 budget_color = ImGui::GetColorU32(ImGuiCol_PlotHistogram, 0.65f);

    const auto sample_point = [&](std::size_t index)
    { return plot.point(float(index) / x_max, std::clamp(values[index] / graph_max, 0.0f, 1.0f)); };

    plot.draw->PushClipRect(plot.min, plot.max, true);

    // 60 FPS reference line.
    const float budget_fraction = frame_budget_ms / graph_max;

    plot.draw->AddLine(plot.point(0.0f, budget_fraction), plot.point(1.0f, budget_fraction), budget_color);

    // Connect actual samples without interpolating the history.
    for (std::size_t i = 1; i < count; ++i)
    {
        plot.draw->AddLine(sample_point(i - 1), sample_point(i), curve_color, 1.5f);
    }

    if (count == 1)
    {
        plot.draw->AddCircleFilled(sample_point(0), 3.0f, curve_color);
    }

    plot.draw->PopClipRect();

    draw_plot_axes(plot, 0.0f, x_max, 0.0f, graph_max);

    if (plot.hovered)
    {
        const float fraction = std::clamp(plot.mouse_fraction(), 0.0f, 1.0f);

        const std::size_t index = std::min(static_cast<std::size_t>(std::lround(fraction * x_max)), count - 1);

        const float x = float(index) / x_max;
        const float y = values[index] / graph_max;

        draw_plot_cursor(plot, x, y);

        ImGui::BeginTooltip();

        ImGui::Text("Sample: %zu / %zu", index + 1, count);
        ImGui::Text("Age: %zu samples", count - index - 1);
        ImGui::Separator();
        ImGui::Text("Duration: %.3f ms", values[index]);

        ImGui::EndTooltip();
    }

    ImGui::TextDisabled("%zu samples | milliseconds", count);

    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram), "60 FPS reference: %.2f ms", frame_budget_ms);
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
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    else if (scope.parent == omega::invalid_cpu_scope)
    {
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
    }

    const bool opened =
        ImGui::TreeNodeEx("##Scope", flags, "%.*s", static_cast<int>(scope.name.size()), scope.name.data());

    ImGui::SetItemTooltip("%.*s", static_cast<int>(scope.name.size()), scope.name.data());

    ImGui::TableSetColumnIndex(1);

    render_time_cell(scope.elapsed_ms, frame_ms);

    ImGui::TableSetColumnIndex(2);

    ImGui::Text("%.3f", scope.self_ms);

    if (opened && has_children)
    {
        for (const auto child : children[id])
        {
            render_cpu_scope(child, scopes, children, frame_ms);
        }

        ImGui::TreePop();
    }

    ImGui::PopID();
}

// GPU profiling

void render_gpu_node(const orendergraph::RenderGraphNodeTiming& node, double accumulated_ms)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);

    ImGui::PushID(static_cast<int>(node.node_index));

    const bool skipped = !node.executed;
    if (skipped)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }

    ImGui::TreeNodeEx("##Node", profiler_node_flags | ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen,
                      "%s", node.name.c_str());

    if (skipped)
        ImGui::PopStyleColor();

    if (node.executed)
    {
        ImGui::SetItemTooltip("%s\nBegin: %.3f ms\nEnd: %.3f ms\nDuration: %.3f ms", node.name.c_str(), node.begin_ms, node.end_ms, node.gpu_time_ms);
    }
    else
    {
        ImGui::SetItemTooltip("%s\nNot executed in this frame", node.name.c_str());
    }

    ImGui::TableSetColumnIndex(1);

    render_time_cell(node.gpu_time_ms, accumulated_ms, node.executed);

    ImGui::PopID();
}

void render_gpu_group(const char* name, double time_ms, const std::vector<uint32_t>& indices,
                      const std::vector<orendergraph::RenderGraphNodeTiming>& nodes, double accumulated_ms)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);

    ImGuiTreeNodeFlags flags = profiler_node_flags;

    const bool has_children = !indices.empty();

    if (!has_children)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }

    const bool opened = ImGui::TreeNodeEx("##Group", flags, "%s", name);

    ImGui::SetItemTooltip("%s\n%zu nodes\nAccumulated node time: %.3f ms", name, indices.size(), time_ms);

    ImGui::TableSetColumnIndex(1);

    render_time_cell(time_ms, accumulated_ms);

    if (opened && has_children)
    {
        for (uint32_t index : indices)
        {
            if (index >= nodes.size())
                continue;

            render_gpu_node(nodes[index], accumulated_ms);
        }

        ImGui::TreePop();
    }
}

// GPU execution timeline

constexpr float timeline_min_zoom = 1.0f;
constexpr float timeline_max_zoom = 32.0f;

ImU32 timeline_feature_color(std::size_t feature_index)
{
    const ImVec4 accent = ImGui::GetStyleColorVec4(ImGuiCol_SliderGrabActive);

    float hue = 0.0f;
    float saturation = 0.0f;
    float value = 0.0f;

    ImGui::ColorConvertRGBtoHSV(accent.x, accent.y, accent.z, hue, saturation, value);

    constexpr float golden_ratio_conjugate = 0.61803398875f;

    hue = std::fmod(hue + float(feature_index) * golden_ratio_conjugate, 1.0f);

    saturation = std::clamp(saturation, 0.40f, 0.75f);
    value = std::clamp(value, 0.65f, 0.95f);

    ImVec4 color{};

    ImGui::ColorConvertHSVtoRGB(hue, saturation, value, color.x, color.y, color.z);

    color.w = 1.0f;

    return ImGui::GetColorU32(color);
}

std::vector<std::size_t> make_timeline_feature_indices(const orenderer::RenderPipelineTimings& timings)
{
    const std::size_t unassigned = timings.features.size();

    std::vector<std::size_t> indices(timings.graph.nodes.size(), unassigned);

    for (std::size_t i = 0; i < timings.features.size(); ++i)
    {
        const auto& feature = timings.features[i];

        for (uint32_t node_index : feature.node_indices)
        {
            if (node_index < indices.size())
            {
                indices[node_index] = i;
            }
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

    ImGui::TextUnformatted(node.name.c_str());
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

} // namespace

namespace omega_editor
{

PerformancePanel::PerformancePanel(const omega::PerformanceSystem& performance, const orenderer::Renderer& renderer)
    : m_performance(performance), m_renderer(renderer)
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
        if (ImGui::BeginTabItem("Frame"))
        {
            render_frame_metrics();

            ImGui::Spacing();

            render_frame_history();

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("CPU"))
        {
            render_cpu_metrics();

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("GPU"))
        {
            render_gpu_metrics(timings);

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::PopID();
}

void PerformancePanel::render_overview(const orenderer::RenderPipelineTimings* timings)
{
    const auto& metrics = m_performance.metrics();

    if (begin_overview("PerformanceOverview"))
    {
        overview_column(0, "Frame Rate");

        ImGui::Text("%.1f FPS", metrics.frame.fps);

        ImGui::TextDisabled("%.2f ms frame", metrics.cpu.frame_ms);

        overview_column(1, "GPU Pipeline");

        if (timings)
        {
            ImGui::Text("%.2f ms", timings->gpu_time_ms);

            ImGui::TextDisabled("Frame %llu", static_cast<unsigned long long>(timings->frame_index));
        }
        else
        {
            ImGui::TextDisabled("-- ms");
            ImGui::TextDisabled("No timing data");
        }

        ImGui::EndTable();
    }
}

void PerformancePanel::render_frame_metrics()
{
    const auto& metrics = m_performance.metrics();

    ImGui::SeparatorText("Frame Statistics");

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

    ImGui::Spacing();

    ImGui::SeparatorText("Frame Budget");

    const double frame_ms = metrics.cpu.frame_ms;

    const float fraction = static_cast<float>(std::max(0.0, frame_ms / frame_budget_ms));

    char overlay[64]{};

    std::snprintf(overlay, sizeof(overlay), "%.2f / %.2f ms", frame_ms, frame_budget_ms);

    const ImGuiCol color = fraction > 1.0f ? ImGuiCol_PlotHistogram : ImGuiCol_SliderGrabActive;

    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImGui::GetStyleColorVec4(color));

    ImGui::ProgressBar(std::min(fraction, 1.0f), ImVec2(-1.0f, 0.0f), overlay);

    ImGui::PopStyleColor();

    ImGui::TextDisabled("%.1f%% of 60 FPS budget", fraction * 100.0f);
}

void PerformancePanel::render_frame_history()
{
    ImGui::SeparatorText("Frame Time History");

    const std::size_t count = std::min(m_performance.frame_history_size(), m_frame_history.size());

    for (std::size_t i = 0; i < count; ++i)
    {
        m_frame_history[i] = static_cast<float>(m_performance.frame_history_at(i));
    }

    render_history_plot("##FrameHistory", m_frame_history.data(), count);
}

void PerformancePanel::render_cpu_metrics()
{
    const auto& metrics = m_performance.metrics();
    const auto& scopes = metrics.cpu.scopes;

    ImGui::SeparatorText("CPU Execution");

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

    // Construct the hierarchy once.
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

    ImGui::Spacing();
    ImGui::SeparatorText("Scope Hierarchy");

    const float time_width = ImGui::GetFontSize() * 6.0f;

    if (ImGui::BeginTable("##CpuProfiler", 3, profiler_table_flags))
    {
        ImGui::TableSetupColumn("Scope", ImGuiTableColumnFlags_WidthStretch, 1.0f);

        ImGui::TableSetupColumn("Total (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);

        ImGui::TableSetupColumn("Self (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);

        ImGui::TableHeadersRow();

        for (const auto root : roots)
        {
            render_cpu_scope(root, scopes, children, metrics.cpu.frame_ms);
        }

        ImGui::EndTable();
    }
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

    // Do not mix measurements from different pipelines.
    if (!m_gpu_pipeline_index || *m_gpu_pipeline_index != pipeline_index)
    {
        m_gpu_pipeline_index = pipeline_index;

        m_gpu_history_size = 0;
        m_last_gpu_frame_index.reset();

        m_timeline_zoom = 1.0f;
        m_timeline_offset = 0.0f;
        m_timeline_selected_node.reset();
    }

    // Only append newly observed completed frames.
    if (m_last_gpu_frame_index && timings->frame_index == *m_last_gpu_frame_index)
    {
        return;
    }

    m_last_gpu_frame_index = timings->frame_index;

    const float value = static_cast<float>(timings->gpu_time_ms);

    if (m_gpu_history_size < m_gpu_history.size())
    {
        m_gpu_history[m_gpu_history_size++] = value;
    }
    else
    {
        std::move(m_gpu_history.begin() + 1, m_gpu_history.end(), m_gpu_history.begin());

        m_gpu_history.back() = value;
    }
}

void PerformancePanel::render_gpu_history()
{
    ImGui::SeparatorText("Pipeline Time History");

    render_history_plot("##GpuHistory", m_gpu_history.data(), m_gpu_history_size);
}

void PerformancePanel::render_gpu_timeline(const orenderer::RenderPipelineTimings& timings)
{
    ImGui::PushID("GpuTimeline");

    ImGui::SeparatorText("Execution Timeline");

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

        ImGui::SliderFloat("##TimelineZoom", &m_timeline_zoom, timeline_min_zoom, timeline_max_zoom, "%.1fx",
                           ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);

        ImGui::EndTable();
    }

    // Keep a non-zero range even if the measured duration is zero.

    const double duration = std::max(timings.gpu_time_ms, 0.001);

    const double visible_duration = duration / double(m_timeline_zoom);

    const double max_offset = std::max(0.0, duration - visible_duration);

    if (begin_properties("TimelineOffset"))
    {
        property("Offset");

        float offset_ms = float(double(m_timeline_offset) * max_offset);

        ImGui::BeginDisabled(max_offset <= 0.0);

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

    // Determine the visible rows.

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

    const float header_height = ImGui::GetTextLineHeightWithSpacing() * 1.8f;

    const float row_height = ImGui::GetFrameHeight() + 2.0f;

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

    // Register the complete timeline as an interactive widget.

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

    draw->AddRectFilled(origin, end, background, 3.0f);

    // Draw alternating row backgrounds.

    for (std::size_t row = 0; row < visible_nodes.size(); ++row)
    {
        if (row % 2 == 0)
            continue;

        const float y = rows_top + float(row) * row_height;

        draw->AddRectFilled(ImVec2(origin.x, y), ImVec2(end.x, y + row_height),
                            ImGui::GetColorU32(ImGuiCol_Header, 0.12f));
    }

    // Time axis

    const int tick_count = std::clamp(static_cast<int>(timeline_width / (font_size * 4.5f)), 1, 10);

    draw->AddText(ImVec2(origin.x + 5.0f, origin.y + 4.0f), disabled_color, "Node");

    for (int tick = 0; tick <= tick_count; ++tick)
    {
        const double fraction = double(tick) / double(tick_count);

        const double time = visible_begin + visible_duration * fraction;

        const float x = time_to_x(time);

        draw->AddLine(ImVec2(x, rows_top - 4.0f), ImVec2(x, end.y), grid_color);

        char label[32]{};

        std::snprintf(label, sizeof(label), "%.2f", time);

        const ImVec2 label_size = ImGui::CalcTextSize(label);

        const float label_x =
            std::clamp(x - label_size.x * 0.5f, timeline_left, std::max(timeline_left, timeline_right - label_size.x));

        draw->AddText(ImVec2(label_x, origin.y + 4.0f), disabled_color, label);
    }

    draw->AddLine(ImVec2(origin.x, rows_top), ImVec2(end.x, rows_top), border_color);

    draw->AddLine(ImVec2(timeline_left, origin.y), ImVec2(timeline_left, end.y), border_color);

    // Render node rows.

    std::optional<std::size_t> hovered_node;

    for (std::size_t row = 0; row < visible_nodes.size(); ++row)
    {
        const std::size_t index = visible_nodes[row];

        const auto& node = nodes[index];

        const std::size_t feature_index = feature_indices[index];

        const ImU32 feature_color = feature_index < timings.features.size()
                                        ? timeline_feature_color(timings.features[feature_index].feature_index)
                                        : ImGui::GetColorU32(ImGuiCol_TextDisabled);

        const float y = rows_top + float(row) * row_height;

        const ImVec2 row_min(origin.x, y);
        const ImVec2 row_max(end.x, y + row_height);

        const bool row_hovered = hovered && ImGui::IsMouseHoveringRect(row_min, row_max);

        if (row_hovered)
        {
            hovered_node = index;

            if (clicked)
            {
                m_timeline_selected_node = node.node_index;
            }
        }

        const bool selected = m_timeline_selected_node && *m_timeline_selected_node == node.node_index;

        if (selected || row_hovered)
        {
            draw->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImGuiCol_HeaderHovered, selected ? 0.45f : 0.20f));
        }

        // Node label and feature color marker.

        const float text_y = y + (row_height - font_size) * 0.5f;

        draw->PushClipRect(row_min, ImVec2(timeline_left - 3.0f, row_max.y), true);

        draw->AddRectFilled(ImVec2(origin.x + 4.0f, y + 5.0f), ImVec2(origin.x + 7.0f, row_max.y - 5.0f),
                            node.executed ? feature_color : disabled_color, 1.0f);

        draw->AddText(ImVec2(origin.x + 12.0f, text_y), node.executed ? text_color : disabled_color, node.name.c_str());

        draw->PopClipRect();

        // Timestamp interval.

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

                draw->AddRectFilled(ImVec2(x0, bar_top), ImVec2(x1, bar_bottom), feature_color, 0.0f);

                if (selected || row_hovered)
                {
                    draw->AddRect(ImVec2(x0, bar_top), ImVec2(x1, bar_bottom), text_color, 0.0f);
                }
            }
        }

        draw->PopClipRect();
    }

    // Outline

    draw->AddRect(origin, end, border_color, 3.0f);

    // Draw a cursor over the shared time axis.

    if (hovered && mouse.x >= timeline_left && mouse.x <= timeline_right)
    {
        draw->AddLine(ImVec2(mouse.x, rows_top), ImVec2(mouse.x, end.y), ImGui::GetColorU32(ImGuiCol_Text, 0.45f));
    }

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

            ImGui::Spacing();
            ImGui::SeparatorText("Selected Node");

            if (begin_properties("SelectedNodeProperties"))
            {
                property("Name");
                ImGui::TextWrapped("%s", selected->name.c_str());

                property("Feature");
                ImGui::TextWrapped("%s", timeline_feature_name(timings, feature_indices[index]).c_str());

                property("Status");

                if (selected->executed)
                {
                    ImGui::TextColored(status_valid_color, "Executed");
                }
                else
                {
                    ImGui::TextDisabled("Skipped");
                }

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
    {
        accumulated_ms += node.gpu_time_ms;
    }

    ImGui::SeparatorText("Pipeline Statistics");

    if (begin_properties("GpuStatistics"))
    {
        property("Pipeline");
        ImGui::Text("%zu", m_renderer.active_pipeline_index() + 1);

        property("Completed Frame");
        ImGui::Text("%llu", static_cast<unsigned long long>(timings->frame_index));

        property("GPU Time");
        ImGui::Text("%.3f ms", timings->gpu_time_ms);

        ImGui::SetItemTooltip("Elapsed GPU time measured between the "
                              "render graph's beginning and ending timestamps.");

        property("Accumulated Node Time");
        ImGui::Text("%.3f ms", accumulated_ms);

        ImGui::SetItemTooltip("Sum of all measured render graph node durations. "
                              "GPU execution intervals may overlap.");

        property("Render Features");
        ImGui::Text("%zu", timings->features.size());

        property("Graph Nodes");
        ImGui::Text("%zu", nodes.size());

        ImGui::EndTable();
    }

    ImGui::Spacing();

    render_gpu_history();

    ImGui::Spacing();

    render_gpu_timeline(*timings);

    ImGui::Spacing();


    ImGui::SeparatorText("Render Feature Hierarchy");

    // Identify nodes that are not associated with a feature.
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

    const float time_width = ImGui::GetFontSize() * 7.0f;

    if (ImGui::BeginTable("##GpuProfiler", 2, profiler_table_flags))
    {
        ImGui::TableSetupColumn("Feature / Node", ImGuiTableColumnFlags_WidthStretch, 1.0f);

        ImGui::TableSetupColumn("GPU (ms)", ImGuiTableColumnFlags_WidthFixed, time_width);

        ImGui::TableHeadersRow();

        for (const auto& feature : timings->features)
        {
            ImGui::PushID(static_cast<int>(feature.feature_index));

            const std::string name =
                feature.name.empty() ? "Feature " + std::to_string(feature.feature_index + 1) : feature.name;

            render_gpu_group(name.c_str(), feature.gpu_time_ms, feature.node_indices, nodes, accumulated_ms);

            ImGui::PopID();
        }

        if (!other_nodes.empty())
        {
            ImGui::PushID("OtherGraphNodes");

            render_gpu_group("Other Graph Nodes", other_nodes_ms, other_nodes, nodes, accumulated_ms);

            ImGui::PopID();
        }

        ImGui::EndTable();
    }
}

} // namespace omega_editor