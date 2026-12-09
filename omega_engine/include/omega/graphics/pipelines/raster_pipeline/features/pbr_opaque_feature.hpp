#ifndef OMEGA_PBR_OPAQUE_FEATURE_HPP
#define OMEGA_PBR_OPAQUE_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>

#include <omega/material/materials/pbr_opaque_material.hpp>

#include <omega/graphics/render_extent.hpp>
#include <omega/graphics/render_view.hpp>
#include <omega/graphics/render_view_pose.hpp>
#include <omega/graphics/render_item.hpp>

#include <functional>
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

class GpuMeshSystem;
class MaterialSystem;
class ILightDataProvider;
class IShadowDataProvider;
class IMaterialDataProvider;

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
    const IMaterialDataProvider& materials;

    GpuMeshSystem& gpu_meshes;
    const MaterialSystem& material_system;

    std::function<uint32_t()> frame_index;
    std::function<RenderExtent()> extent;
    std::function<RenderView()> view;
    std::function<RenderViewPose()> view_pose;
    std::function<void(std::vector<RenderItem<PbrOpaqueMaterial>>&)> render_items;

    Vector4 clear_color{0.0f, 0.0f, 0.0f, 1.0f};
};

class PbrOpaqueRenderFeature : public orenderer::IRenderFeature
{
  public:
    PbrOpaqueRenderFeature(const PbrOpaqueRenderFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void set_view_provider(std::function<RenderView()> view, std::function<RenderViewPose()> pose);

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* node() const { return m_pbr_node; }
    orendergraph::ResourceHandle<ogfx::Image> out_image() const { return m_out_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const { return m_out_image_view; }
    orendergraph::ResourceHandle<ogfx::Image> depth_image() const { return m_depth_image; }
    orendergraph::ResourceHandle<ogfx::ImageView> depth_image_view() const { return m_depth_image_view; }

  private:

    PbrOpaqueRenderFeatureDesc m_desc;

    RenderExtent m_extent;
    RenderExtent resolve_extent() const;

    std::vector<RenderItem<PbrOpaqueMaterial>> m_render_items;

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_pbr_node = nullptr;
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

    void describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_resource_layouts(orendergraph::RasterContext::Desc& desc);
    void describe_resource_sets(orendergraph::RasterContext::Desc& desc);

    void execute(ogfx::CommandBuffer& cmd);
    void bind_frame_sets(ogfx::CommandBuffer& cmd);
    void push_frame_constants(ogfx::CommandBuffer& cmd);
    void draw_renderables(ogfx::CommandBuffer& cmd);
};

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_FEATURE_HPP