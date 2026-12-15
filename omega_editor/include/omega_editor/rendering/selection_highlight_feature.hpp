#ifndef OMEGA_EDITOR_SELECTION_HIGHLIGHT_FEATURE_HPP
#define OMEGA_EDITOR_SELECTION_HIGHLIGHT_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/graphics/render_view.hpp>
#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>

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

    std::function<omega::RenderView()> view;
};

class SelectionHighlightFeature : public orenderer::IRenderFeature
{
  public:
    explicit SelectionHighlightFeature(const SelectionHighlightFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void set_viewport_size(uint32_t width, uint32_t height);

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

    float m_line_thickness = 2.0f;

    orendergraph::RenderGraphNode<orendergraph::RasterContext>* m_line_node = nullptr;

    void create_frame_resources(orendergraph::RenderGraph& rg);

    void add_line_node(orendergraph::RenderGraph& rg);

    void describe_framebuffer(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc);

    void describe_line_pipeline(orendergraph::RasterContext::Desc& desc);

    void prepare_lines(orendergraph::RenderGraph& rg);

    void draw_lines(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, orendergraph::RasterContext& context);
};

} // namespace omega_editor

#endif