#ifndef ORENDERGRAPH_RENDER_GRAPH_PROFILER_HPP
#define ORENDERGRAPH_RENDER_GRAPH_PROFILER_HPP

#include <orendergraph/render_graph_timings.hpp>

#include <ogfx/pipeline_stage.hpp>
#include <ogfx/query_pool.hpp>
#include <ogfx/timestamp_properties.hpp>

#include <memory>
#include <optional>
#include <vector>

namespace ogfx
{
class Device;
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{

class RenderGraphProfiler
{
  public:
    explicit RenderGraphProfiler(ogfx::Device& device);

    void configure(uint32_t frame_count, const ogfx::TimestampProperties& properties);

    bool enabled() const;

    void begin(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint64_t frame_index,
               const std::vector<RenderGraphNodeTiming>& nodes);
    void end(ogfx::CommandBuffer& cmd, uint32_t frame_slot);

    void begin_node(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint32_t execution_index);
    void end_node(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint32_t execution_index);

    std::optional<RenderGraphTimings> collect(uint32_t frame_slot);

  private:
    struct FrameData
    {
        std::unique_ptr<ogfx::QueryPool> query_pool;

        std::vector<uint64_t> timestamps;

        std::vector<uint32_t> executed_node_indices;

        RenderGraphTimings timings;

        bool pending = false;
    };

    void write_timestamp(ogfx::CommandBuffer& cmd, FrameData& frame, uint32_t query, ogfx::PipelineStage stage);

    ogfx::Device& m_device;

    ogfx::TimestampProperties m_timestamp_properties{};

    std::vector<FrameData> m_frames;
};

} // namespace orendergraph

#endif // ORENDERGRAPH_RENDER_GRAPH_PROFILER_HPP
