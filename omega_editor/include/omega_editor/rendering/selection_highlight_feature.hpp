#ifndef OMEGA_EDITOR_SELECTION_HIGHLIGHT_FEATURE_HPP
#define OMEGA_EDITOR_SELECTION_HIGHLIGHT_FEATURE_HPP

#include <omega_editor/rendering/selection_highlight_settings.hpp>

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/graphics/render_view.hpp>
#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>

#include <orendergraph/node_context/compute_context.hpp>

#include <omega/graphics/assets/assets/mesh/gpu_mesh_representation.hpp>

#include <cstdint>
#include <functional>
#include <vector>

namespace ogfx
{

class Image;
class ImageView;
class CommandBuffer;

} // namespace ogfx

namespace orendergraph
{

class RenderGraph;
struct IResourceAccess;

template <typename TContext> class RenderGraphNode;

} // namespace orendergraph

namespace omega
{

class GraphicsSystem;
class AssetUsageContext;

} // namespace omega

namespace omega_editor
{

class HighlightDrawList;

struct SelectionHighlightFeatureDesc
{
    orendergraph::ResourceHandle<ogfx::Image> color_image;
    orendergraph::ResourceHandle<ogfx::ImageView> color_image_view;

    orendergraph::ResourceHandle<ogfx::Image> depth_image;
    orendergraph::ResourceHandle<ogfx::ImageView> depth_image_view;

    omega::GraphicsSystem& graphics;

    const HighlightDrawList& draw_list;
    const SelectionHighlightSettings& settings;

    std::function<omega::RenderView()> view;
};

class SelectionHighlightFeature : public orenderer::IRenderFeature
{
  public:
    explicit SelectionHighlightFeature(const SelectionHighlightFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void set_viewport_size(uint32_t width, uint32_t height);

    void prepare(omega::AssetUsageContext& usage);

  private:
    struct FrameResources
    {
        omega::DynamicBuffer line_vertices;

        orendergraph::IResourceAccess* vertex_read = nullptr;
    };

    SelectionHighlightFeatureDesc m_desc;

    std::vector<FrameResources> m_frames;

    uint32_t m_line_vertex_count = 0;

    uint32_t m_viewport_width = 0;
    uint32_t m_viewport_height = 0;

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_line_node = nullptr;

    void create_frame_resources(orendergraph::RenderGraph& rg);

    void add_line_node(orendergraph::RenderGraph& rg);

    void describe_framebuffer(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc,
                              orendergraph::ResourceHandle<ogfx::Image> color_image,
                              orendergraph::ResourceHandle<ogfx::ImageView> color_view);

    void describe_line_pipeline(orendergraph::RasterContext::Desc& desc);

    void prepare_lines(orendergraph::RenderGraph& rg);

    void draw_lines(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, orendergraph::RasterContext& context);

    struct PreparedMesh
    {
        omega::GpuMeshDrawData mesh;

        omega::Matrix4 model{1.0f};

        ogfx::VertexInputStateDesc vertex_input;
    };

    std::vector<PreparedMesh> m_prepared_meshes;

    void draw_mask_mesh(ogfx::CommandBuffer& cmd, const PreparedMesh& prepared);

    enum class MaskPass
    {
        Visible,
        Complete
    };

    struct MaskPipeline
    {
        ogfx::VertexInputStateDesc vertex_input;

        MaskPass pass = MaskPass::Visible;

        ogfx::GraphicsPipeline* pipeline = nullptr;
    };

    std::vector<MaskPipeline> m_mask_pipelines;

    ogfx::GraphicsPipeline* get_mask_pipeline(orendergraph::RenderGraph& rg,
                                              const ogfx::VertexInputStateDesc& vertex_input, MaskPass pass);

    void release_mask_pipelines(orendergraph::RenderGraph& rg);

    omega::Vector4 m_outline_color{1.0f};

    // Selection mask resources
    orendergraph::ResourceHandle<ogfx::Image> m_selection_mask;

    orendergraph::ResourceHandle<ogfx::ImageView> m_selection_mask_view;

    // Render graph nodes
    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_mask_node = nullptr;

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_outline_node = nullptr;

    // Resources
    void create_mask_resources(orendergraph::RenderGraph& rg);

    // Selection mask
    void add_mask_node(orendergraph::RenderGraph& rg);

    void describe_mask_pipeline(orendergraph::RasterContext::Desc& desc);

    void draw_mask(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, orendergraph::RasterContext& context);

    // Outline composition
    void add_outline_node(orendergraph::RenderGraph& rg);

    orendergraph::ResourceWriteDesc outline_resource_write() const;

    void update_outline_dispatch(orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc);

    void compose_outline(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context,
                         const orendergraph::ComputeContext::Desc& desc);

    ogfx::GraphicsPipeline* m_occluded_line_pipeline = nullptr;

    ogfx::GraphicsPipeline* m_always_line_pipeline = nullptr;

    void create_line_pipeline_variants(orendergraph::RenderGraph& rg);

    void release_line_pipeline_variants(orendergraph::RenderGraph& rg);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SELECTION_HIGHLIGHT_FEATURE_HPP
