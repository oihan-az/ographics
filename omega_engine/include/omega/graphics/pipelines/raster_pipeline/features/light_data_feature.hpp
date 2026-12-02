#ifndef OMEGA_LIGHT_DATA_FEATURE_HPP
#define OMEGA_LIGHT_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>
#include <orendergraph/resource_descriptors.hpp>

#include <omega/core/component/component_event.hpp>
#include <omega/frames_in_flight/frame_event_queue.hpp>
#include <omega/graphics/resources/gpu_component_buffer.hpp>
#include <omega/graphics/resources/gpu_light_data.hpp>

#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>

#include <cstdint>
#include <vector>

namespace ogfx
{

class ResourceSet;
class CommandBuffer;

} // namespace ogfx

namespace orendergraph
{

class RenderGraph;
template <typename TContext> class RenderGraphNode;

} // namespace orendergraph

namespace omega
{

class ComponentSystem;
class EventSystem;
class TransformSystem;
class GraphicsSystem;

struct GpuLightCounts
{
    uint32_t directional_light_count = 0;
    uint32_t point_light_count = 0;
    uint32_t spot_light_count = 0;
    uint32_t padding = 0;
};

static_assert(sizeof(GpuLightCounts) == 16);

struct LightDataFeatureDesc
{
    ComponentSystem& components;
    EventSystem& events;
    TransformSystem& transforms;
    GraphicsSystem& graphics;
};

class LightDataFeature : public orenderer::IRenderFeature
{
  public:
    LightDataFeature(const LightDataFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

    const ogfx::ResourceSetLayoutDesc& resource_set_layout_desc() const
    {
        return m_resource_set_layout_desc;
    }

    ogfx::ResourceSet* resource_set(uint32_t frame_index) const;

    GpuLightCounts light_counts(uint32_t frame_index) const;

  private:
    struct FrameResources
    {
        ComponentGpuBuffer<DirectionalLight> directional_lights;
        ComponentGpuBuffer<PointLight> point_lights;
        ComponentGpuBuffer<SpotLight> spot_lights;

        orendergraph::ResourceWriteDesc directional_light_write;
        orendergraph::ResourceWriteDesc point_light_write;
        orendergraph::ResourceWriteDesc spot_light_write;

        FrameResources(ComponentSystem& components)
            : directional_lights(components), point_lights(components), spot_lights(components)
        {
        }
    };

    LightDataFeatureDesc m_desc;

    FrameEventQueue<ComponentEvent<DirectionalLight>> m_directional_light_events;
    FrameEventQueue<ComponentEvent<PointLight>> m_point_light_events;
    FrameEventQueue<ComponentEvent<SpotLight>> m_spot_light_events;

    std::vector<FrameResources> m_frame_resources;

    ogfx::ResourceSetLayoutDesc m_resource_set_layout_desc;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void create_frame_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc);

    void pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                     orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node);

    void update_lights(orendergraph::RenderGraph& rg, FrameResources& frame);
};

} // namespace omega

#endif // OMEGA_LIGHT_DATA_FEATURE_HPP