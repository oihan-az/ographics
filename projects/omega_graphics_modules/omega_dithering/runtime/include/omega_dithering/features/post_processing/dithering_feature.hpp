#ifndef OMEGA_DITHERING_FEATURE_HPP
#define OMEGA_DITHERING_FEATURE_HPP

#include <omega_dithering/settings.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <orenderer/render_feature.hpp>

#include <orendergraph/resource_handle.hpp>

namespace ogfx
{
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ComputeContext;
} // namespace orendergraph

namespace omega
{

class GraphicsSystem;

struct DitheringFeatureDesc
{
    orendergraph::ResourceHandle<ogfx::Image> input_image;
    orendergraph::ResourceHandle<ogfx::ImageView> input_image_view;

    GraphicsSystem& graphics;

    bool allow_color_attachment = false;
    DitheringSettings settings{};
};

class DitheringFeature : public orenderer::IRenderFeature
{
  public:
    explicit DitheringFeature(const DitheringFeatureDesc& desc);

    DitheringSettings settings() const { return m_desc.settings; }
    void set_settings(DitheringSettings settings) { m_desc.settings = settings; }

    auto input_image() const { return m_desc.input_image; }
    auto input_image_view() const { return m_desc.input_image_view; }

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::ResourceHandle<ogfx::Image> out_image() const { return m_out_image; }

    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const { return m_out_view; }

  private:
    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    DitheringFeatureDesc m_desc;

    orendergraph::ResourceHandle<ogfx::Image> m_out_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_out_view;

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_dithering_node = nullptr;
};

} // namespace omega

#endif // OMEGA_DITHERING_FEATURE_HPP
