#ifndef OMEGA_SHADOW_MAP_GEN_HPP
#define OMEGA_SHADOW_MAP_GEN_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/resource_handle.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <omega_ecs/component/component_event.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega_graphics/frames_in_flight/frame_event_queue.hpp>

#include <omega_shadows/shadows/atlas/shadow_atlas_manager.hpp>
#include <omega_shadows/shadows/atlas/shadow_change_journal.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_shadows/shadows/point_shadow.hpp>
#include <omega_shadows/shadows/shadow_cascades.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>
#include <omega_shadows/shadows/spot_shadow.hpp>
#include <omega_shadows/shadows/shadow_lod.hpp>

#include <omega_lights/lighting/directional_light.hpp>
#include <omega_lights/lighting/point_light.hpp>
#include <omega_lights/lighting/spot_light.hpp>

#include <omega_graphics/camera/camera_system.hpp>
#include <omega_graphics/camera/camera_type.hpp>
#include <omega_scene/transform/transform.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/assets/assets/material/material_binding_cache.hpp>
#include <memory>
#include <cstdint>
#include <deque>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ogfx
{
class CommandBuffer;
class ResourceSet;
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

enum class ShadowMapType : uint8_t
{
    Directional,
    Spot,
    Point
};

struct ShadowMapGenDesc
{
    Entity camera;
    CameraType camera_type = CameraType::Perspective;

    ComponentSystem& components;
    EventSystem& events;
    TransformSystem& transforms;
    CameraSystem& cameras;
    GraphicsSystem& graphics;

    ShadowAtlasSettings atlas_settings{};
    ShadowLodSettings lod_settings{};
    uint32_t reserved_sampled_images = 0;
};

class ShadowMapGen : public orenderer::IRenderFeature
{
  public:
    ShadowMapGen(const ShadowMapGenDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void begin_prepare();
    void prepare_caster(AssetUsageContext& usage, const GpuMeshDrawData& mesh, const Matrix4& model,
                        const ResolvedMaterial& resolved);

    void set_camera(Entity camera, CameraType camera_type)
    {
        m_desc.camera = camera;
        m_desc.camera_type = camera_type;
        m_camera_dirty = true;
    }

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* node() const { return m_shadow_node; }

    struct DirectionalCascadeInfo
    {
        ShadowCascade cascade;
        ShadowCascadeProjection projection;
    };

    struct ShadowViewInfo
    {
        ShadowAtlasPlacement placement;
        Matrix4 view_projection{1.0f};
        uint32_t resolution = 0;
    };

    struct AtlasPageInfo
    {
        ShadowAtlasPageHandle handle;
        orendergraph::ResourceHandle<ogfx::Image> image;
        orendergraph::ResourceHandle<ogfx::ImageView> sampled_view;
        uint32_t resolution = 0;
    };

    uint32_t view_count(ShadowMapType type, Entity light) const;
    std::optional<ShadowViewInfo> shadow_view(ShadowMapType type, Entity light, uint32_t index = 0) const;

    uint32_t cascade_count(Entity light) const;
    const DirectionalCascadeInfo* cascade_info(Entity light, uint32_t index) const;

    std::vector<AtlasPageInfo> atlas_pages() const;
    std::optional<AtlasPageInfo> atlas_page(ShadowAtlasPageHandle page) const;
    uint32_t atlas_page_count() const { return m_atlases.page_count(); }
    const ShadowAtlasSettings& atlas_settings() const { return m_atlases.settings(); }
    uint32_t page_budget() const { return m_atlases.page_budget(); }
    bool set_page_budget(uint32_t budget);
    const ShadowAtlasSettings& requested_atlas_settings() const { return m_desc.atlas_settings; }
    uint32_t requested_page_budget() const
    {
        return requested_atlas_settings() == atlas_settings() ? page_budget() : m_pending_budget;
    }
    uint32_t atlas_page_limit() const { return m_page_limit; }
    bool set_atlas_configuration(const ShadowAtlasSettings& atlas, uint32_t budget);
    bool take_pipeline_rebuild_request() override;

    ShadowChangeBatch changes_since(uint64_t cursor) const { return m_change_journal.changes_since(cursor); }
    void prune_changes_through(uint64_t sequence) { m_change_journal.prune_through(sequence); }

    orendergraph::ResourceHandle<ogfx::Image> image(ShadowMapType type, Entity light, uint32_t index = 0) const;
    orendergraph::ResourceHandle<ogfx::ImageView> sampled_view(ShadowMapType type, Entity light,
                                                               uint32_t index = 0) const;
    orendergraph::ResourceHandle<ogfx::ImageView> fallback_view(ShadowMapType type) const;

    const ShadowLodSettings& lod_settings() const { return m_desc.lod_settings; }
    void set_lod_settings(const ShadowLodSettings& settings) { m_desc.lod_settings = settings; }
    const ShadowLodState* lod_state(ShadowMapType type, Entity light) const;

    bool is_pending(ShadowMapType type, Entity light) const;

  private:
    struct AtlasPageResource
    {
        ShadowAtlasPageHandle handle;
        orendergraph::ResourceHandle<ogfx::Image> image;
        orendergraph::ResourceHandle<ogfx::ImageView> sampled_view;
        uint32_t framebuffer_index = 0;
        uint32_t resolution = 0;
        bool initialized = false;
    };

    struct ShadowView
    {
        ShadowAtlasPlacement placement;
        Matrix4 view_projection{1.0f};
        uint32_t resolution = 0;
        std::optional<DirectionalCascadeInfo> cascade_info;
    };

    struct RequestedView
    {
        Matrix4 view_projection{1.0f};
        uint32_t resolution = 0;
        std::optional<DirectionalCascadeInfo> cascade_info;
    };

    using ShadowRegistry = std::unordered_map<Entity, std::vector<ShadowView>, EntityHash>;
    using DirtyLights = std::unordered_set<Entity, EntityHash>;
    using ShadowLodRegistry = std::unordered_map<Entity, ShadowLodState, EntityHash>;

    struct RetiredAtlasRegion
    {
        ShadowAtlasRegionHandle handle;
        uint32_t frames_remaining = 0;
    };

    struct RetiredAtlasPage
    {
        AtlasPageResource resource;
        uint32_t frames_remaining = 0;
    };

    ShadowMapGenDesc m_desc;
    ShadowAtlasManager m_atlases;
    uint32_t m_page_limit = 0;
    uint32_t m_pending_budget = 0;
    bool m_rebuild_requested = false;
    ShadowChangeJournal m_change_journal;

    FrameEventQueue<ComponentEvent<DirectionalShadow>> m_directional_shadow_events;
    FrameEventQueue<ComponentEvent<SpotShadow>> m_spot_shadow_events;
    FrameEventQueue<ComponentEvent<PointShadow>> m_point_shadow_events;

    FrameEventQueue<ComponentEvent<DirectionalLight>> m_directional_light_events;
    FrameEventQueue<ComponentEvent<SpotLight>> m_spot_light_events;
    FrameEventQueue<ComponentEvent<PointLight>> m_point_light_events;

    FrameEventQueue<ComponentEvent<PerspectiveCamera>> m_perspective_camera_events;
    FrameEventQueue<ComponentEvent<OrthogonalCamera>> m_orthogonal_camera_events;

    ShadowRegistry m_directional_views;
    ShadowRegistry m_spot_views;
    ShadowRegistry m_point_views;

    ShadowLodRegistry m_spot_lod;
    ShadowLodRegistry m_point_lod;

    DirtyLights m_pending_directional;
    DirtyLights m_pending_spot;
    DirtyLights m_pending_point;

    std::unordered_map<uint32_t, AtlasPageResource> m_atlas_pages;
    AtlasPageResource m_atlas_fallback;
    std::deque<RetiredAtlasRegion> m_retired_atlas_regions;
    std::vector<RetiredAtlasPage> m_retired_atlas_pages;

    bool m_initial_sync = true;
    bool m_camera_dirty = true;
    bool m_retry_pending = false;

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_shadow_node = nullptr;

    void add_node(orendergraph::RenderGraph& rg);

    std::optional<ShadowLodCamera> lod_camera() const;
    void evaluate_local_shadow_lod(DirtyLights& spot_dirty, DirtyLights& point_dirty);
    uint32_t local_shadow_resolution(const ShadowLodRegistry& registry, Entity light,
                                     uint32_t configured_resolution) const;

    AtlasPageResource create_atlas_page_resource(orendergraph::RenderGraph& rg, uint32_t resolution);
    void destroy_atlas_page_resource(orendergraph::RenderGraph& rg, AtlasPageResource& page);
    void ensure_atlas_page_resource(orendergraph::RenderGraph& rg, ShadowAtlasPageHandle page);

    bool update_views(orendergraph::RenderGraph& rg, ShadowRegistry& registry, Entity light,
                      const std::vector<RequestedView>& requests, bool preserve_existing = false);
    void remove_views(ShadowRegistry& registry, Entity light);
    void retire_atlas_region(ShadowAtlasRegionHandle handle);
    bool collect_retired_atlas_regions();
    void retire_atlas_page(AtlasPageResource handle);
    void retire_empty_atlas_pages();
    void collect_retired_atlas_pages(orendergraph::RenderGraph& rg);
    void compact_atlas();

    bool synchronize_directional(orendergraph::RenderGraph& rg, Entity light);
    bool synchronize_spot(orendergraph::RenderGraph& rg, Entity light);
    bool synchronize_point(orendergraph::RenderGraph& rg, Entity light);
    void process_events(orendergraph::RenderGraph& rg, bool retry_pending);

    void initialize_atlas_fallback(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
    void transition_all(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, bool to_depth_attachment);
    void execute_shadow_passes(ogfx::CommandBuffer& cmd);
    void execute_registry(ogfx::CommandBuffer& cmd, const ShadowRegistry& registry);

    void render_shadow_view(ogfx::CommandBuffer& cmd, const ShadowView& view);
    void draw_shadow_casters(ogfx::CommandBuffer& cmd, const Matrix4& view_projection);

    const ShadowRegistry& registry(ShadowMapType type) const;

    struct ShadowCasterDraw
    {
        GpuMeshDrawData mesh;
        Matrix4 model{1.0f};

        const ogfx::ResourceSet* material_set = nullptr;

        float alpha_factor = 1.0f;
        float alpha_cutoff = 0.5f;

        uint32_t flags = 0;
    };
    std::vector<ShadowCasterDraw> m_shadow_casters;
    std::unique_ptr<MaterialBindingCache> m_bindings;
    ogfx::Sampler* m_material_sampler = nullptr;
};

} // namespace omega

#endif // OMEGA_SHADOW_MAP_GEN_HPP
