#ifndef OMEGA_SHADOW_DATA_FEATURE_HPP
#define OMEGA_SHADOW_DATA_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>
#include <orendergraph/resource_descriptors.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega_ecs/component/component_event.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega_graphics/frames_in_flight/frame_event_queue.hpp>
#include <omega_graphics/resources/gpu_component_buffer.hpp>
#include <omega_graphics/resources/gpu_dynamic_buffer.hpp>
#include <omega_shadows/resources/gpu_shadow_atlas_data.hpp>
#include <omega_shadows/resources/shadow_data_provider.hpp>

#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>

#include <omega_shadows/shadows/atlas/shadow_atlas_manager.hpp>
#include <omega_shadows/shadows/atlas/shadow_view_range_table.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>

#include <cstdint>
#include <limits>
#include <unordered_set>
#include <vector>

namespace ogfx
{

class CommandBuffer;
class ResourceSet;
class ImageView;
class Sampler;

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
class GraphicsSystem;
class ShadowMapGen;

struct ShadowDataFeatureDesc
{
    ShadowMapGen& shadows;
    ComponentSystem& components;
    EventSystem& events;
    GraphicsSystem& graphics;
};

class ShadowDataFeature : public orenderer::IRenderFeature, public IShadowDataProvider
{
  public:
    ShadowDataFeature(const ShadowDataFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const { return m_node; }

    const ogfx::ResourceSetLayoutDesc& shadow_data_layout_desc() const override { return m_shadow_data_layout_desc; }

    const ogfx::ResourceSetLayoutDesc& atlas_layout_desc() const override { return m_atlas_layout_desc; }

    ogfx::ResourceSet* shadow_data_set(uint32_t frame_index) const override;
    ogfx::ResourceSet* atlas_set(uint32_t frame_index) const override;

    uint32_t max_atlas_descriptors() const override { return m_max_atlas_descriptors; }

  private:
    struct FrameResources
    {
        ComponentGpuBuffer<DirectionalLight, GpuAtlasShadowLookup> directional_shadow_lookup;
        ComponentGpuBuffer<SpotLight, GpuAtlasShadowLookup> spot_shadow_lookup;
        ComponentGpuBuffer<PointLight, GpuAtlasShadowLookup> point_shadow_lookup;

        ComponentGpuBuffer<DirectionalShadow, GpuAtlasShadowHeader> directional_shadows;
        ComponentGpuBuffer<SpotShadow, GpuAtlasShadowHeader> spot_shadows;
        ComponentGpuBuffer<PointShadow, GpuAtlasShadowHeader> point_shadows;

        ShadowViewRangeTable shadow_view_ranges;
        DynamicBuffer shadow_views;

        orendergraph::ResourceWriteDesc directional_shadow_write;
        orendergraph::ResourceWriteDesc spot_shadow_write;
        orendergraph::ResourceWriteDesc point_shadow_write;

        orendergraph::ResourceWriteDesc directional_lookup_write;
        orendergraph::ResourceWriteDesc spot_lookup_write;
        orendergraph::ResourceWriteDesc point_lookup_write;

        orendergraph::ResourceWriteDesc shadow_views_write;

        uint64_t last_shadow_change_sequence = 0;
        bool shadows_initialized = false;

        uint32_t shadow_data_set_index = std::numeric_limits<uint32_t>::max();
        uint32_t atlas_set_index = std::numeric_limits<uint32_t>::max();

        struct PageBinding
        {
            uint32_t generation = 0;
            orendergraph::ResourceHandle<ogfx::ImageView> view;
        };

        std::vector<PageBinding> atlas_bindings;

        FrameResources(ComponentSystem& components)
            : directional_shadow_lookup(components),
              spot_shadow_lookup(components),
              point_shadow_lookup(components),
              directional_shadows(components),
              spot_shadows(components),
              point_shadows(components)
        {
        }
    };

    ShadowDataFeatureDesc m_desc;

    FrameEventQueue<ComponentEvent<DirectionalLight>> m_directional_light_events;
    FrameEventQueue<ComponentEvent<PointLight>> m_point_light_events;
    FrameEventQueue<ComponentEvent<SpotLight>> m_spot_light_events;

    FrameEventQueue<ComponentEvent<DirectionalShadow>> m_directional_shadow_events;
    FrameEventQueue<ComponentEvent<SpotShadow>> m_spot_shadow_events;
    FrameEventQueue<ComponentEvent<PointShadow>> m_point_shadow_events;

    std::vector<FrameResources> m_frame_resources;

    ogfx::ResourceSetLayoutDesc m_shadow_data_layout_desc;
    ogfx::ResourceSetLayoutDesc m_atlas_layout_desc;

    uint32_t m_max_atlas_descriptors = 0;

    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_depth_sampler;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void validate_shadow_limits(orendergraph::RenderGraph& rg);
    void create_frame_resources(orendergraph::RenderGraph& rg);
    void create_resources(orendergraph::RenderGraph& rg);
    void create_resource_layouts();
    void add_node(orendergraph::RenderGraph& rg);

    void describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc);

    void pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                     orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node);

    void synchronize_shadow_range(FrameResources& frame, ShadowMapType type, Entity light);

    GpuAtlasShadowView make_gpu_shadow_view(ShadowMapType type, Entity light, uint32_t view_index) const;

    void upload_shadow_views(orendergraph::RenderGraph& rg, FrameResources& frame,
                             const std::unordered_set<ShadowViewOwner, ShadowViewOwnerHash>& dirty, bool full_snapshot);

    void update_atlas_descriptors(orendergraph::RenderGraph& rg, FrameResources& frame);

    void update_shadows(orendergraph::RenderGraph& rg, FrameResources& frame);
};

} // namespace omega

#endif // OMEGA_SHADOW_DATA_FEATURE_HPP
