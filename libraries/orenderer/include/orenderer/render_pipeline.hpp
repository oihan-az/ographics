#ifndef ORENDERER_RENDER_PIPELINE_HPP
#define ORENDERER_RENDER_PIPELINE_HPP

#include <orendergraph/render_graph.hpp>
#include <orenderer/render_feature.hpp>
#include <orenderer/render_feature_context.hpp>
#include <orenderer/render_pipeline_timings.hpp>

#include <memory>
#include <vector>
#include <optional>

namespace ogfx
{

class PhysicalDevice;
class Device;
class ResourceAllocator;
class CommandBuffer;

} // namespace ogfx

namespace orendergraph
{

class ResourcePoolRegistry;

} // namespace orendergraph

namespace orenderer
{

class RenderPipeline
{
  public:
    RenderPipeline(ogfx::PhysicalDevice& physical_device, ogfx::Device& device,
                   ogfx::ResourceAllocator& resource_allocator, orendergraph::ResourcePoolRegistry& shared_registry);

    virtual ~RenderPipeline() = default;

    template <typename TFeature, typename TDesc> TFeature& add_feature(const TDesc& desc, std::string_view name = {});

    void begin_setup();
    void compile();
    void execute(ogfx::CommandBuffer& command_buffer, uint32_t frame_slot, uint64_t frame_index);
    void on_swapchain_recreated();

    void configure_profiling(uint32_t frame_count, const ogfx::TimestampProperties& properties);
    void collect_timings(uint32_t frame_slot);
    const std::optional<RenderPipelineTimings>& timings() const;

    const std::vector<std::unique_ptr<IRenderFeature>>& features() const;
    orendergraph::RenderGraph& render_graph();

  protected:
    orendergraph::RenderGraph m_render_graph;
    orendergraph::ResourcePoolRegistry& m_shared_registry;

  private:
    std::vector<std::unique_ptr<IRenderFeature>> m_features;

    struct FeatureNodeRange
    {
        uint32_t first_node = 0;
        uint32_t end_node = 0;

        std::string name;
    };

    std::vector<FeatureNodeRange> m_feature_node_ranges;
    std::vector<std::vector<FeatureNodeRange>> m_frame_feature_node_ranges;
    std::optional<RenderPipelineTimings> m_timings;
};

} // namespace orenderer

#include <orenderer/render_pipeline.tpp>

#endif // ORENDERER_RENDER_PIPELINE_HPP
