#ifndef OMEGA_EDITOR_PERFORMANCE_PANEL_CONTENT_HPP
#define OMEGA_EDITOR_PERFORMANCE_PANEL_CONTENT_HPP

#include <omega_editor/layout/panel_content.hpp>

#include <omega/core/performance/performance_system.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace orenderer
{
class Renderer;
struct RenderPipelineTimings;
} // namespace orenderer

namespace omega
{
class GpuMemoryMonitor;
class GraphicsAssetSystem;
} // namespace omega

namespace omega_editor
{

class PerformancePanel : public PanelContent
{
  public:
    PerformancePanel(const omega::PerformanceSystem& performance, 
                     const orenderer::Renderer& renderer, const omega::GpuMemoryMonitor& gpu_memory_monitor,
                     const omega::GraphicsAssetSystem& assets);

    const char* title() const override;
    void render() override;

  private:
    void render_overview(const orenderer::RenderPipelineTimings* timings);

    void render_frame_metrics();
    void render_frame_history();
    void render_cpu_metrics();

    void render_gpu_metrics(const orenderer::RenderPipelineTimings* timings);

    void render_gpu_history();
    void render_gpu_timeline(const orenderer::RenderPipelineTimings& timings);

    void update_gpu_history(const orenderer::RenderPipelineTimings* timings);

    void render_memory_metrics();
    void render_ram_metrics();
    void render_gpu_memory_metrics();
    void render_asset_memory_metrics();

    const omega::PerformanceSystem& m_performance;
    const orenderer::Renderer& m_renderer;
    const omega::GpuMemoryMonitor& m_gpu_memory_monitor;
    const omega::GraphicsAssetSystem& m_assets;

    static constexpr std::size_t history_capacity = omega::PerformanceSystem::history_capacity;

    std::array<float, history_capacity> m_frame_history{};
    std::array<float, history_capacity> m_gpu_history{};

    std::size_t m_gpu_history_size = 0;

    float m_timeline_zoom = 1.0f;
    float m_timeline_offset = 0.0f;

    bool m_timeline_hide_skipped = false;

    std::optional<uint32_t> m_timeline_selected_node;

    std::optional<std::size_t> m_gpu_pipeline_index;
    std::optional<uint64_t> m_last_gpu_frame_index;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PERFORMANCE_PANEL_CONTENT_HPP