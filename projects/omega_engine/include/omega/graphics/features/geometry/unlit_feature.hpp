#ifndef OMEGA_UNLIT_FEATURE_HPP
#define OMEGA_UNLIT_FEATURE_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>
#include <omega/graphics/render_extent.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega/graphics/assets/assets/material/material_binding_cache.hpp>
#include <ogfx/sampler.hpp>

#include <memory>
#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <ogfx/graphics_pipeline.hpp>

#include <vector>

namespace orendergraph
{
template <typename TContext> class RenderGraphNode;
} // namespace orendergraph

namespace omega
{

// Draws all renderable geometry with its base color when available, without lighting
class UnlitRenderFeature : public orenderer::IRenderFeature
{
  public:
    explicit UnlitRenderFeature(const ScenePipelineDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;
    void prepare(AssetUsageContext& usage);
    void update(const SceneFrameContext& frame);
    ScenePipelineOutput output() const;

  private:
    struct PreparedDraw
    {
        GpuMeshDrawData mesh;
        Matrix4 model;
        ogfx::VertexInputStateDesc vertex_input;
        Vector4 base_color{0.5f, 0.5f, 0.5f, 1.0f};
        bool alpha_mask = false;
        float alpha_cutoff = 0.5f;
        const ogfx::ResourceSet* material_set = nullptr;
    };

    struct PipelineVariant
    {
        ogfx::VertexInputStateDesc vertex_input;
        bool textured = false;
        ogfx::GraphicsPipeline* pipeline = nullptr;
    };

    ScenePipelineDesc m_desc;
    RenderExtent m_extent{};
    ScenePipelineImage m_color{};
    ScenePipelineImage m_depth{};
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_node = nullptr;
    std::vector<PreparedDraw> m_prepared;
    std::vector<PipelineVariant> m_variants;
    std::unique_ptr<MaterialBindingCache> m_bindings;
    orendergraph::ResourceHandle<ogfx::Sampler> m_material_sampler;
    ogfx::Sampler* m_material_sampler_ptr = nullptr;
    ogfx::Shader* m_textured_vertex = nullptr;
    ogfx::Shader* m_textured_fragment = nullptr;

    RenderExtent resolve_extent() const;
    void create_output_resources(orendergraph::RenderGraph& rg);
    void describe_extent(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    void describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);
    ogfx::GraphicsPipeline* get_pipeline(orendergraph::RenderGraph& rg, const ogfx::VertexInputStateDesc& input,
                                         bool textured);
    void execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
};

} // namespace omega

#endif // OMEGA_UNLIT_FEATURE_HPP
