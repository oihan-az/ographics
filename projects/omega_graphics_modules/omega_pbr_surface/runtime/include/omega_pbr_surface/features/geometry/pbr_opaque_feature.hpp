#ifndef OMEGA_PBR_OPAQUE_FEATURE_HPP
#define OMEGA_PBR_OPAQUE_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/compute_context.hpp>
#include <orendergraph/node_context/raster_context.hpp>

#include <omega_pbr_surface/pbr_surface_settings.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>

#include <omega_graphics/render_extent.hpp>
#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>
#include <omega_graphics/render_item.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/assets/assets/material/material_binding_cache.hpp>
#include <array>
#include <functional>
#include <memory>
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
class TransformSystem;
using PbrItemProvider = std::function<void(std::vector<RenderItem<PbrOpaqueMaterial>>&)>;
PbrItemProvider make_pbr_item_provider(ComponentSystem& components, TransformSystem& transforms);

class GraphicsSystem;
class ILightDataProvider;
class IShadowDataProvider;

struct PbrOpaqueRenderFeatureDesc
{
    orendergraph::ResourceHandle<ogfx::Image> irradiance_map;
    orendergraph::ResourceHandle<ogfx::ImageView> irradiance_map_view;
    orendergraph::ResourceHandle<ogfx::Image> environment_map;
    orendergraph::ResourceHandle<ogfx::ImageView> environment_map_view;
    orendergraph::ResourceHandle<ogfx::Image> brdf_lut;
    orendergraph::ResourceHandle<ogfx::ImageView> brdf_lut_view;

    const ILightDataProvider& lights;
    const IShadowDataProvider& shadows;
    GraphicsSystem& graphics;

    std::function<uint32_t()> frame_index;
    std::function<RenderExtent()> extent;
    std::function<RenderView()> view;
    std::function<RenderViewPose()> view_pose;
    std::function<void(std::vector<RenderItem<PbrOpaqueMaterial>>&)> render_items;

    Vector4 clear_color{0.0f, 0.0f, 0.0f, 1.0f};
    PbrSurfaceSettings settings{};
};

class PbrOpaqueRenderFeature : public orenderer::IRenderFeature
{
  public:
    PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    PbrSurfaceSettings settings() const { return m_desc.settings; }
    void set_settings(PbrSurfaceSettings s) { m_desc.settings = validated_pbr_surface(s); }

    void prepare(AssetUsageContext&, AssetRequest request = {});
    size_t prepared_draw_count() const { return m_prepared.size(); }
    bool has_prepared_draws() const { return !m_prepared.empty(); }

    void set_view_provider(std::function<RenderView()> view, std::function<RenderViewPose()> pose);

    // Light and shadow providers synchronize with the pass that produces HDR color
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* node() const { return m_lighting_node; }
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* geometry_node() const { return m_geometry_node; }
    orendergraph::ResourceHandle<ogfx::Image> out_image() const { return m_out_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const { return m_out_image_view; }
    orendergraph::ResourceHandle<ogfx::Image> depth_image() const { return m_depth_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> depth_image_view() const { return m_depth_image_view; }

  private:
    PbrOpaqueRenderFeatureDesc m_desc;

    RenderExtent m_extent;
    RenderExtent resolve_extent() const;

    struct PreparedDraw
    {
        GpuMeshDrawData mesh;
        Matrix4 model;
        OpaqueMaterial opaque;
        PbrOpaqueMaterial material;
        const ogfx::ResourceSet* opaque_set = nullptr;
        const ogfx::ResourceSet* pbr_set = nullptr;
    };
    std::vector<RenderItem<PbrOpaqueMaterial>> m_render_items;
    std::vector<PreparedDraw> m_prepared;
    std::unique_ptr<MaterialBindingCache> m_bindings;
    orendergraph::ResourceHandle<ogfx::Sampler> m_material_sampler;
    ogfx::Sampler* m_material_sampler_ptr = nullptr;

    struct GBufferTarget
    {
        orendergraph::ResourceHandle<ogfx::Image> image;
        orendergraph::ResourceHandle<ogfx::ImageView> view;
    };
    std::array<GBufferTarget, 3> m_gbuffer{};
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_geometry_node = nullptr;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_lighting_node = nullptr;
    orendergraph::ResourceHandle<ogfx::Image> m_out_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_out_image_view;
    orendergraph::ResourceHandle<ogfx::Image> m_depth_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_depth_image_view;
    orendergraph::ResourceHandle<ogfx::Sampler> m_environment_sampler;
    orendergraph::ResourceHandle<ogfx::Sampler> m_brdf_lut_sampler;

    void validate_shadow_limits(orendergraph::RenderGraph& rg);

    void create_output_resources(orendergraph::RenderGraph& rg);
    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void describe_targets(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_lighting(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);
    void set_dispatch_size(orendergraph::ComputeContext::Desc& desc) const;
    void execute_lighting(ogfx::CommandBuffer& cmd);
    void describe_resource_layouts(orendergraph::ResourceSetContext::Desc& desc);
    void describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc);

  protected:
    static PbrOpaqueRenderFeatureDesc pass_desc(const PbrOpaqueRenderFeature& source) { return source.m_desc; }
    virtual bool uses_gbuffer() const { return true; }
    virtual const char* pass_name() const { return "PBR G-Buffer"; }
    virtual const char* fragment_shader() const;
    virtual void execute(ogfx::CommandBuffer& cmd);
    void bind_frame_sets(ogfx::CommandBuffer& cmd);
    void push_frame_constants(ogfx::CommandBuffer& cmd, const PbrOpaqueRenderFeature& source);
    void draw_renderables(ogfx::CommandBuffer& cmd, const PbrOpaqueRenderFeature& source);
};

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_FEATURE_HPP
