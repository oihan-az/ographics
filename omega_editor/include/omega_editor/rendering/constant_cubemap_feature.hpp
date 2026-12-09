#ifndef OMEGA_CONSTANT_CUBEMAP_FEATURE_HPP
#define OMEGA_CONSTANT_CUBEMAP_FEATURE_HPP

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>
#include <orendergraph/resource_handle.hpp>

#include <omega/core/math/vector3.hpp>
#include <omega/graphics/resources/gpu_dynamic_buffer.hpp>

namespace ogfx
{
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ResourceSetContext;
} // namespace orendergraph

namespace omega_editor
{

struct ConstantCubemapFeatureDesc
{
    omega::Vector3 color{0.0f};
};

class ConstantCubemapFeature : public orenderer::IRenderFeature
{
  public:
    ConstantCubemapFeature(const ConstantCubemapFeatureDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::ResourceHandle<ogfx::Image> out_image() const
    {
        return m_image;
    }

    orendergraph::ResourceHandle<ogfx::ImageView> out_image_view() const
    {
        return m_image_view;
    }

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* node() const
    {
        return m_node;
    }

  private:
    ConstantCubemapFeatureDesc m_desc;

    omega::DynamicBuffer m_staging;

    orendergraph::ResourceHandle<ogfx::Image> m_image;
    orendergraph::ResourceHandle<ogfx::ImageView> m_image_view;

    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>* m_node = nullptr;

    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    void execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd);
};

} // namespace omega_editor

#endif // OMEGA_CONSTANT_CUBEMAP_FEATURE_HPP