#ifndef OMEGA_EDITOR_VIEWPORT_MESH_FEATURE_HPP
#define OMEGA_EDITOR_VIEWPORT_MESH_FEATURE_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <omega_graphics/render_extent.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <ogfx/graphics_pipeline.hpp>

#include <vector>

namespace orendergraph
{
template <typename TContext> class RenderGraphNode;
} // namespace orendergraph

namespace omega_editor
{

enum class ViewportMeshMode
{
    Unlit,
    Wireframe
};
struct ViewportMeshFeatureDesc
{
    omega::ScenePipelineDesc scene;
    ViewportMeshMode mode;
};

class ViewportMeshRenderFeature : public orenderer::IRenderFeature
{
  public:
    explicit ViewportMeshRenderFeature(const ViewportMeshFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;
    void prepare(omega::AssetUsageContext& usage);
    void update(const omega::SceneFrameContext& frame);
    omega::ScenePipelineOutput output() const;

  private:
    struct PreparedDraw
    {
        omega::GpuMeshDrawData mesh;
        omega::Matrix4 model;
        ogfx::VertexInputStateDesc vertex_input;
    };

    struct PipelineVariant
    {
        ogfx::VertexInputStateDesc vertex_input;
        bool wireframe = false;
        ogfx::GraphicsPipeline* pipeline = nullptr;
    };

    omega::ScenePipelineDesc m_desc;
    ViewportMeshMode m_mode;
    omega::RenderExtent m_extent{};
    omega::ScenePipelineImage m_color{};
    omega::ScenePipelineImage m_depth{};
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_node = nullptr;
    std::vector<PreparedDraw> m_prepared;
    std::vector<PipelineVariant> m_variants;

    omega::RenderExtent resolve_extent() const;
    void create_output_resources(orendergraph::RenderGraph& rg);
    void describe_extent(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    ogfx::GraphicsPipeline* get_pipeline(orendergraph::RenderGraph& rg, const ogfx::VertexInputStateDesc& input,
                                         bool wireframe);
    void draw_pass(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, bool wireframe);
    void execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_VIEWPORT_MESH_FEATURE_HPP
