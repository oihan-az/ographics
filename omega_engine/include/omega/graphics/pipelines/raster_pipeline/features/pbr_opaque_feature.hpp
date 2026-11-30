#ifndef OMEGA_PBR_OPAQUE_FEATURE_HPP
#define OMEGA_PBR_OPAQUE_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/resource_descriptors.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/camera/camera_type.hpp>
#include <omega/core/component/component_event.hpp>
#include <omega/core/entity/entity.hpp>
#include <omega/frames_in_flight/frame_event_queue.hpp>
#include <omega/graphics/resources/gpu_component_buffer.hpp>
#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>
#include <omega/graphics/resources/resource_set_cache.hpp>
#include <omega/graphics/resources/gpu_shadow_atlas_data.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/shadows/atlas/shadow_atlas_manager.hpp>
#include <omega/shadows/atlas/shadow_view_range_table.hpp>
#include <omega/texture/texture_handle.hpp>
#include <omega/texture/texture_view_handle.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ogfx
{
class Image;
class ImageView;
class CommandBuffer;
class Sampler;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
struct RasterContext;
template <typename TContext> class RenderGraphNode;
} // namespace orendergraph

namespace omega
{

class ComponentSystem;
class EventSystem;
class TransformSystem;
class CameraSystem;
class GraphicsSystem;
class ShadowMapGen;
template <typename Handle, typename Hash> class ResourceSetCache;

struct ShadowHeaderSlots
{
    std::unordered_map<Entity, uint32_t, EntityHash> entries;
    std::vector<uint32_t> free_indices;
    uint32_t next_index = 0;

    uint32_t acquire(Entity light)
    {
        if (const auto it = entries.find(light); it != entries.end())
            return it->second;

        uint32_t index;

        if (!free_indices.empty())
        {
            index = free_indices.back();
            free_indices.pop_back();
        }
        else
        {
            if (next_index == std::numeric_limits<uint32_t>::max())
                throw std::overflow_error("Shadow header slots exhausted");

            index = next_index++;
        }

        entries.emplace(light, index);
        return index;
    }

    std::optional<uint32_t> find(Entity light) const
    {
        const auto it = entries.find(light);
        if (it == entries.end())
            return std::nullopt;

        return it->second;
    }

    void release(Entity light)
    {
        const auto it = entries.find(light);
        if (it == entries.end())
            return;

        free_indices.push_back(it->second);
        entries.erase(it);
    }
};

struct PbrOpaqueRenderFeatureDesc
{
    Entity camera;
    CameraType camera_type;

    orendergraph::ResourceHandle<ogfx::Image> irradiance_map;
    orendergraph::ResourceHandle<ogfx::ImageView> irradiance_map_view;
    orendergraph::ResourceHandle<ogfx::Image> environment_map;
    orendergraph::ResourceHandle<ogfx::ImageView> environment_map_view;
    orendergraph::ResourceHandle<ogfx::Image> brdf_lut;
    orendergraph::ResourceHandle<ogfx::ImageView> brdf_lut_view;

    ShadowMapGen& shadows;
    ComponentSystem& components;
    EventSystem& events;
    TransformSystem& transforms;
    CameraSystem& cameras;
    GraphicsSystem& graphics;
};

class PbrOpaqueRenderFeature : public orenderer::IRenderFeature
{
  public:
    PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;
    void set_camera(Entity camera, CameraType camera_type);

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* node() const { return m_pbr_node; }
    orendergraph::ResourceHandle<ogfx::Image> out_image() const { return m_out_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const { return m_out_image_view; }
    orendergraph::ResourceHandle<ogfx::Image> depth_image() const { return m_depth_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> depth_image_view() const { return m_depth_image_view; }

  private:
    using PbrMaterialHandle = MaterialHandle<PbrOpaqueMaterial>;
    using PbrMaterialHash = MaterialHandleHash<PbrOpaqueMaterial>;

    struct ShadowDirtyRecords
    {
        std::array<std::vector<uint32_t>, 3> headers;
        std::array<std::vector<uint32_t>, 3> lookups;
        std::vector<uint32_t> views;
    };

    struct FrameResources
    {
        ComponentGpuBuffer<DirectionalLight> directional_lights;
        ComponentGpuBuffer<PointLight> point_lights;
        ComponentGpuBuffer<SpotLight> spot_lights;

        ShadowViewRangeTable shadow_view_ranges;

        DynamicBuffer directional_shadows;
        DynamicBuffer spot_shadows;
        DynamicBuffer point_shadows;
        DynamicBuffer shadow_views;

        DynamicBuffer directional_shadow_lookup;
        DynamicBuffer spot_shadow_lookup;
        DynamicBuffer point_shadow_lookup;

        orendergraph::ResourceWriteDesc directional_light_write;
        orendergraph::ResourceWriteDesc point_light_write;
        orendergraph::ResourceWriteDesc spot_light_write;

        orendergraph::ResourceWriteDesc directional_shadow_write;
        orendergraph::ResourceWriteDesc spot_shadow_write;
        orendergraph::ResourceWriteDesc point_shadow_write;
        orendergraph::ResourceWriteDesc shadow_views_write;

        orendergraph::ResourceWriteDesc directional_lookup_write;
        orendergraph::ResourceWriteDesc spot_lookup_write;
        orendergraph::ResourceWriteDesc point_lookup_write;

        uint64_t last_shadow_change_sequence = 0;
        bool shadows_initialized = false;

        std::array<ShadowHeaderSlots, 3> shadow_header_slots;
        std::array<std::vector<GpuAtlasShadowHeader>, 3> shadow_header_data;
        std::array<std::vector<GpuAtlasShadowLookup>, 3> shadow_lookup_data;
        std::vector<GpuAtlasShadowView> shadow_view_data;
        std::array<std::vector<Entity>, 3> light_order;
        std::array<bool, 3> light_order_dirty{};

        uint32_t shadow_data_set_index = std::numeric_limits<uint32_t>::max();
        uint32_t atlas_set_index = std::numeric_limits<uint32_t>::max();
        bool materials_initialized = false;
        bool default_material_acquired = false;

        struct PageBinding
        {
            uint32_t generation = 0;
            orendergraph::ResourceHandle<ogfx::ImageView> view;
        };
        std::vector<PageBinding> atlas_bindings;

        std::unordered_map<Entity, PbrMaterialHandle, EntityHash> renderable_materials;
        std::unique_ptr<ResourceSetCache<PbrMaterialHandle, PbrMaterialHash>> material_resource_sets;
        std::unordered_set<PbrMaterialHandle, PbrMaterialHash> pending_materials;

        FrameResources(ComponentSystem& components)
            : directional_lights(components), point_lights(components), spot_lights(components)
        {}
    };

    PbrOpaqueRenderFeatureDesc m_desc;
    PbrMaterialHandle m_default_material{};

    FrameEventQueue<ComponentEvent<PbrOpaqueRenderable>> m_renderable_events;
    FrameEventQueue<ComponentEvent<DirectionalLight>> m_directional_light_events;
    FrameEventQueue<ComponentEvent<PointLight>> m_point_light_events;
    FrameEventQueue<ComponentEvent<SpotLight>> m_spot_light_events;

    std::vector<FrameResources> m_frame_resources;
    std::unordered_map<TextureHandle, TextureViewHandle, TextureHandleHash> m_texture_views;

    uint32_t m_max_atlas_descriptors = 0;
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_pbr_node = nullptr;
    orendergraph::ResourceHandle<ogfx::Image> m_out_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_out_image_view;
    orendergraph::ResourceHandle<ogfx::Image> m_depth_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_depth_image_view;
    orendergraph::ResourceHandle<ogfx::Sampler> m_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_environment_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_brdf_lut_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_shadow_depth_sampler;

    void validate_shadow_limits(orendergraph::RenderGraph& rg);
    void create_frame_resources(orendergraph::RenderGraph& rg);
    void create_output_resources(orendergraph::RenderGraph& rg);
    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_resource_layouts(orendergraph::RasterContext::Desc& desc);
    void describe_resource_sets(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);

    void pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                     orendergraph::RenderGraphNode<orendergraph::RasterContext>& node);
    void update_lights(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, FrameResources& frame);
    void update_shadow_light(FrameResources& frame, ShadowMapType type, Entity light, ShadowDirtyRecords& dirty);
    void reconcile_light_lookups(FrameResources& frame, ShadowDirtyRecords& dirty, bool force_all);
    void upload_shadow_changes(orendergraph::RenderGraph& rg, FrameResources& frame, ShadowDirtyRecords& dirty);
    void update_atlas_descriptors(orendergraph::RenderGraph& rg, FrameResources& frame);
    void update_shadows(orendergraph::RenderGraph& rg, FrameResources& frame);
    void update_materials(FrameResources& frame);

    void execute(ogfx::CommandBuffer& cmd, FrameResources& frame);
    void bind_frame_sets(ogfx::CommandBuffer& cmd, const FrameResources& frame);
    void push_frame_constants(ogfx::CommandBuffer& cmd);
    void draw_renderables(ogfx::CommandBuffer& cmd, FrameResources& frame);
};

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_FEATURE_HPP