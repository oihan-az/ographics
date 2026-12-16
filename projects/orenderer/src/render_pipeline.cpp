#include <orenderer/render_pipeline.hpp>

namespace orenderer
{

RenderPipeline::RenderPipeline(ogfx::PhysicalDevice& physical_device, ogfx::Device& device,
                               ogfx::ResourceAllocator& resource_allocator,
                               orendergraph::ResourcePoolRegistry& shared_registry)
    : m_render_graph(physical_device, device, resource_allocator), m_shared_registry(shared_registry)
{
}

void RenderPipeline::begin_setup()
{
    m_features.clear();
    m_feature_node_ranges.clear();
}

void RenderPipeline::compile()
{
    m_render_graph.compile();
}

void RenderPipeline::configure_profiling(uint32_t frame_count, const ogfx::TimestampProperties& properties)
{
    m_render_graph.configure_profiling(frame_count, properties);

    m_frame_feature_node_ranges.clear();
    m_timings.reset();

    if (m_render_graph.profiling_enabled())
        m_frame_feature_node_ranges.resize(frame_count);
}

void RenderPipeline::execute(ogfx::CommandBuffer& command_buffer, uint32_t frame_slot, uint64_t frame_index)
{
    if (m_render_graph.profiling_enabled())
        m_frame_feature_node_ranges.at(frame_slot) = m_feature_node_ranges;

    m_render_graph.execute(command_buffer, frame_slot, frame_index);
}

void RenderPipeline::collect_timings(uint32_t frame_slot)
{
    auto graph_timings = m_render_graph.collect_timings(frame_slot);
    if (!graph_timings)
        return;

    RenderPipelineTimings timings{};

    timings.frame_index = graph_timings->frame_index;
    timings.gpu_time_ms = graph_timings->gpu_time_ms;
    timings.graph = std::move(*graph_timings);

    const auto& feature_ranges = m_frame_feature_node_ranges.at(frame_slot);
    timings.features.resize(feature_ranges.size());
    for (uint32_t i = 0; i < feature_ranges.size(); ++i)
    {
        auto& feature_timings = timings.features[i];
        feature_timings.feature_index = i;
        const auto& range = feature_ranges[i];
        feature_timings.name = range.name;

        for (uint32_t j = 0; j < timings.graph.nodes.size(); ++j)
        {
            const auto& node = timings.graph.nodes[j];
            if (node.node_index >= range.first_node && node.node_index < range.end_node)
            {
                feature_timings.gpu_time_ms += node.gpu_time_ms;
                feature_timings.node_indices.push_back(j);
            }
        }
    }

    if (!m_timings || timings.frame_index >= m_timings->frame_index)
        m_timings = std::move(timings);
}

const std::optional<RenderPipelineTimings>& RenderPipeline::timings() const
{
    return m_timings;
}

void RenderPipeline::on_swapchain_recreated()
{
    RenderFeatureContext context(m_render_graph);
    for (std::unique_ptr<IRenderFeature>& render_feature : m_features)
    {
        render_feature->on_swapchain_recreated(context);
    }
}

const std::vector<std::unique_ptr<IRenderFeature>>& RenderPipeline::features() const
{
    return m_features;
}

orendergraph::RenderGraph& RenderPipeline::render_graph()
{
    return m_render_graph;
}

} // namespace orenderer
