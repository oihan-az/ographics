#ifndef OMEGA_ATMOSPHERE_SKY_FEATURE_HPP
#define OMEGA_ATMOSPHERE_SKY_FEATURE_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <orenderer/render_feature.hpp>

namespace orendergraph
{
template <typename TContext> class RenderGraphNode;
struct ComputeContext;
} // namespace orendergraph

namespace omega
{

class EnvironmentMapGen;

struct AtmosphereSkyFeatureDesc
{
    const EnvironmentMapGen& atmosphere;
    ScenePipelineImage color;
    ScenePipelineImage depth;
    CameraSystem& cameras;
    TransformSystem& transforms;
    CameraType camera_type;
};

class AtmosphereSkyFeature final : public orenderer::IRenderFeature
{
  public:
    explicit AtmosphereSkyFeature(const AtmosphereSkyFeatureDesc& desc) : m_desc(desc) {}

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;
    void set_camera_type(CameraType type) { m_desc.camera_type = type; }

  private:
    AtmosphereSkyFeatureDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
};

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SKY_FEATURE_HPP
