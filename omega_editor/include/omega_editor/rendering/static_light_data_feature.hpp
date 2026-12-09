#ifndef OMEGA_STATIC_LIGHT_DATA_FEATURE_HPP
#define OMEGA_STATIC_LIGHT_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>

#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>
#include <omega/graphics/resources/light_data_provider.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>

#include <omega/core/math/matrix4.hpp>

#include <vector>

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ResourceSetContext;
} // namespace orendergraph

namespace omega_editor
{

template <typename T>
struct StaticLight
{
    T light{};
    omega::Matrix4 m2w{1.0f};
};

struct StaticLightDataFeatureDesc
{
    std::vector<StaticLight<omega::DirectionalLight>> directional_lights;
    std::vector<StaticLight<omega::PointLight>> point_lights;
    std::vector<StaticLight<omega::SpotLight>> spot_lights;
};

class StaticLightDataFeature : public orenderer::IRenderFeature, public omega::ILightDataProvider
{
  public:
    StaticLightDataFeature(const StaticLightDataFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

    const ogfx::ResourceSetLayoutDesc& resource_set_layout_desc() const override
    {
        return m_resource_set_layout_desc;
    }

    ogfx::ResourceSet* resource_set(uint32_t frame_index) const override;

    omega::GpuLightCounts light_counts(uint32_t frame_index) const override;

  private:
    StaticLightDataFeatureDesc m_desc;

    omega::DynamicBuffer m_directional_lights;
    omega::DynamicBuffer m_point_lights;
    omega::DynamicBuffer m_spot_lights;

    omega::GpuLightCounts m_light_counts{};

    ogfx::ResourceSetLayoutDesc m_resource_set_layout_desc;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc);
};

} // namespace omega_editor

#endif // OMEGA_STATIC_LIGHT_DATA_FEATURE_HPP