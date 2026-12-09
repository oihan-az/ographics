#ifndef OMEGA_EMPTY_SHADOW_DATA_FEATURE_HPP
#define OMEGA_EMPTY_SHADOW_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>
#include <omega/graphics/resources/gpu_light_data.hpp>
#include <omega/graphics/resources/gpu_shadow_atlas_data.hpp>
#include <omega/graphics/resources/shadow_data_provider.hpp>

namespace ogfx
{
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ResourceSetContext;
} // namespace orendergraph

namespace omega_editor
{

struct EmptyShadowDataFeatureDesc
{
    omega::GpuLightCounts light_counts{};
};

class EmptyShadowDataFeature : public orenderer::IRenderFeature, public omega::IShadowDataProvider
{
  public:
    EmptyShadowDataFeature(const EmptyShadowDataFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

    const ogfx::ResourceSetLayoutDesc& shadow_data_layout_desc() const override
    {
        return m_shadow_data_layout_desc;
    }

    const ogfx::ResourceSetLayoutDesc& atlas_layout_desc() const override
    {
        return m_atlas_layout_desc;
    }

    ogfx::ResourceSet* shadow_data_set(uint32_t frame_index) const override;
    ogfx::ResourceSet* atlas_set(uint32_t frame_index) const override;

    uint32_t max_atlas_descriptors() const override
    {
        return 1;
    }

  private:
    EmptyShadowDataFeatureDesc m_desc;

    omega::DynamicBuffer m_shadow_headers;
    omega::DynamicBuffer m_shadow_views;

    omega::DynamicBuffer m_directional_lookup;
    omega::DynamicBuffer m_spot_lookup;
    omega::DynamicBuffer m_point_lookup;

    omega::DynamicBuffer m_fallback_staging;

    orendergraph::ResourceHandle<ogfx::Image> m_fallback_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_fallback_view;

    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_depth_sampler;

    ogfx::ResourceSetLayoutDesc m_shadow_data_layout_desc;
    ogfx::ResourceSetLayoutDesc m_atlas_layout_desc;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    bool m_fallback_initialized = false;

    void create_resources(orendergraph::RenderGraph& rg);
    void create_buffers(orendergraph::RenderGraph& rg);
    void create_fallback(orendergraph::RenderGraph& rg);
    void initialize_fallback(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);

    void add_node(orendergraph::RenderGraph& rg);
    void describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc);
};

} // namespace omega_editor

#endif // OMEGA_EMPTY_SHADOW_DATA_FEATURE_HPP