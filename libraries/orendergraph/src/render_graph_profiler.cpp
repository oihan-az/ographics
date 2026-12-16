#include <orendergraph/render_graph_profiler.hpp>

#include <ogfx/command_buffer.hpp>

#include <limits>
#include <stdexcept>
#include <utility>

namespace orendergraph
{

RenderGraphProfiler::RenderGraphProfiler(ogfx::Device& device) : m_device(device) {}

void RenderGraphProfiler::configure(uint32_t frame_count, const ogfx::TimestampProperties& properties)
{
    m_frames.clear();

    m_timestamp_properties = properties;
    if (!m_timestamp_properties.supported())
        return;

    m_frames.resize(frame_count);
}

bool RenderGraphProfiler::enabled() const
{
    return !m_frames.empty();
}

void RenderGraphProfiler::begin(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint64_t frame_index,
                                const std::vector<RenderGraphNodeTiming>& nodes)
{
    if (!enabled())
        return;

    auto& frame = m_frames.at(frame_slot);
    if (frame.pending)
    {
        throw std::logic_error("RenderGraphProfiler: previous timings not collected");
    }

    constexpr uint32_t max_query_count = std::numeric_limits<uint32_t>::max();
    if (nodes.size() > (max_query_count - 2) / 2)
    {
        throw std::overflow_error("RenderGraphProfiler: too many nodes");
    }

    const uint32_t query_count = 2 + static_cast<uint32_t>(nodes.size()) * 2;
    if (!frame.query_pool || frame.query_pool->query_count() < query_count)
    {
        ogfx::QueryPoolDesc desc{};
        desc.type = ogfx::QueryType::Timestamp;
        desc.query_count = query_count;

        frame.query_pool = std::make_unique<ogfx::QueryPool>(m_device, desc);
    }

    frame.timestamps.resize(query_count);

    frame.executed_node_indices.clear();
    frame.executed_node_indices.reserve(nodes.size());

    frame.timings.frame_index = frame_index;
    frame.timings.gpu_time_ms = 0.0;
    frame.timings.nodes = nodes;

    for (auto& node : frame.timings.nodes)
    {
        node.begin_ms = 0.0;
        node.end_ms = 0.0;
        node.gpu_time_ms = 0.0;
        node.executed = false;
    }

    ogfx::QueryPoolResetInfo reset_info{};
    reset_info.query_pool = frame.query_pool.get();
    reset_info.first_query = 0;
    reset_info.query_count = query_count;

    cmd.reset_query_pool(reset_info);

    write_timestamp(cmd, frame, 0, ogfx::PipelineStage::TopOfPipe);
}

void RenderGraphProfiler::end(ogfx::CommandBuffer& cmd, uint32_t frame_slot)
{
    if (!enabled())
        return;

    auto& frame = m_frames.at(frame_slot);
    write_timestamp(cmd, frame, 1, ogfx::PipelineStage::BottomOfPipe);

    frame.pending = true;
}

void RenderGraphProfiler::begin_node(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint32_t execution_index)
{
    if (!enabled())
        return;

    auto& frame = m_frames.at(frame_slot);
    const uint32_t query_index = 2 + static_cast<uint32_t>(frame.executed_node_indices.size()) * 2;
    frame.executed_node_indices.push_back(execution_index);

    write_timestamp(cmd, frame, query_index, ogfx::PipelineStage::TopOfPipe);
}

void RenderGraphProfiler::end_node(ogfx::CommandBuffer& cmd, uint32_t frame_slot, uint32_t execution_index)
{
    if (!enabled())
        return;

    auto& frame = m_frames.at(frame_slot);
    if (frame.executed_node_indices.empty() || frame.executed_node_indices.back() != execution_index)
    {
        throw std::logic_error("RenderGraphProfiler: mismatched node timestamps");
    }

    const uint32_t query_index = 3 + static_cast<uint32_t>(frame.executed_node_indices.size() - 1) * 2;
    write_timestamp(cmd, frame, query_index, ogfx::PipelineStage::BottomOfPipe);
}

void RenderGraphProfiler::write_timestamp(ogfx::CommandBuffer& cmd, FrameData& frame, uint32_t query,
                                          ogfx::PipelineStage stage)
{
    ogfx::TimestampWriteInfo info{};
    info.query_pool = frame.query_pool.get();
    info.query = query;
    info.stage = stage;

    cmd.write_timestamp(info);
}

std::optional<RenderGraphTimings> RenderGraphProfiler::collect(uint32_t frame_slot)
{
    if (!enabled())
        return std::nullopt;

    auto& frame = m_frames.at(frame_slot);
    if (!frame.pending)
        return std::nullopt;

    const uint32_t executed_node_count = static_cast<uint32_t>(frame.executed_node_indices.size());

    const uint32_t query_count = 2 + executed_node_count * 2;

    ogfx::QueryPoolReadInfo read_info{};
    read_info.first_query = 0;
    read_info.query_count = query_count;
    read_info.data = frame.timestamps.data();

    if (!frame.query_pool->read(read_info))
    {
        throw std::logic_error("RenderGraphProfiler: pending queries are not available");
    }

    const uint64_t graph_begin = frame.timestamps[0];
    const uint64_t graph_end = frame.timestamps[1];

    frame.timings.gpu_time_ms = m_timestamp_properties.elapsed_ms(graph_begin, graph_end);

    for (uint32_t i = 0; i < executed_node_count; ++i)
    {
        const uint32_t execution_index = frame.executed_node_indices[i];

        const uint32_t begin_query = 2 + i * 2;
        const uint32_t end_query = begin_query + 1;

        const uint64_t node_begin = frame.timestamps[begin_query];
        const uint64_t node_end = frame.timestamps[end_query];

        auto& node = frame.timings.nodes[execution_index];

        node.begin_ms = m_timestamp_properties.elapsed_ms(graph_begin, node_begin);
        node.end_ms = m_timestamp_properties.elapsed_ms(graph_begin, node_end);
        node.gpu_time_ms = m_timestamp_properties.elapsed_ms(node_begin, node_end);
        node.executed = true;
    }

    frame.pending = false;

    return std::move(frame.timings);
}

} // namespace orendergraph
