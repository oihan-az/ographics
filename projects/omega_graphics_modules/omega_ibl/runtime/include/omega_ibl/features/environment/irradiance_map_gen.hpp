#ifndef OMEGA_IRRADIANCE_MAP_GEN_HPP
#define OMEGA_IRRADIANCE_MAP_GEN_HPP

#include <omega_ibl/ibl/ibl_settings.hpp>
#include <orenderer/render_feature.hpp>
#include <orendergraph/resource_handle.hpp>

namespace ogfx
{
class Image;
class ImageView;
class Sampler;
} // namespace ogfx

namespace orendergraph
{
class RenderGraph;
template <typename TContext> class RenderGraphNode;
struct ComputeContext;
} // namespace orendergraph

namespace omega
{

struct IrradianceMapGenDesc
{
    orendergraph::ResourceHandle<ogfx::Image> environment_map;
    orendergraph::ResourceHandle<ogfx::ImageView> environment_map_view;
    IblSettings settings{};
};

class IrradianceMapGen : public orenderer::IRenderFeature
{
  public:
    explicit IrradianceMapGen(const IrradianceMapGenDesc& desc);

    const IblSettings& settings() const { return m_desc.settings; }
    void set_settings(const IblSettings& value) { m_desc.settings = validated_ibl(value); }

    void build(orenderer::RenderFeatureContext& ctx) override;

    orendergraph::ResourceHandle<ogfx::Image> irradiance_map() const { return m_irradiance_map; }

    orendergraph::ResourceHandle<ogfx::ImageView> irradiance_map_view() const { return m_irradiance_map_view; }

  private:
    void create_resources(orendergraph::RenderGraph& rg);
    void add_node(orendergraph::RenderGraph& rg);

    IrradianceMapGenDesc m_desc;

    orendergraph::ResourceHandle<ogfx::Image> m_irradiance_map;
    orendergraph::ResourceHandle<ogfx::ImageView> m_irradiance_map_view;
    orendergraph::ResourceHandle<ogfx::ImageView> m_irradiance_storage_view;
    orendergraph::ResourceHandle<ogfx::Sampler> m_environment_sampler;

    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_irradiance_node = nullptr;
};

} // namespace omega

#endif // OMEGA_IRRADIANCE_MAP_GEN_HPP
