#ifndef OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP
#define OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>
#include <omega/graphics/resources/shadow_debug_resources.hpp>
#include <omega/graphics/render_view.hpp>
#include <omega/graphics/render_view_pose.hpp>

#include <orenderer/render_feature.hpp>
#include <orendergraph/node_context/compute_context.hpp>

#include <functional>
#include <optional>

namespace ogfx
{
class CommandBuffer;
} // namespace ogfx

namespace orendergraph
{
template <typename TContext> class RenderGraphNode;
} // namespace orendergraph

namespace omega_editor
{

struct ShadowCascadeVisualizationDesc
{
    omega::ScenePipelineImage color;
    omega::ScenePipelineImage depth;
    omega::ShadowDebugResources resources;
    omega::GraphicsSystem& graphics;
    omega::ComponentSystem& components;
    std::function<omega::RenderView()> view;
    std::function<omega::RenderViewPose()> pose;
};

class ShadowCascadeVisualization : public orenderer::IRenderFeature
{
  public:
    explicit ShadowCascadeVisualization(const ShadowCascadeVisualizationDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    void set_enabled(bool enabled) { m_enabled = enabled; }
    void draw_settings();

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    uint32_t light_index(uint32_t count) const;
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);

    ShadowCascadeVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    bool m_enabled = false;
    std::optional<omega::Entity> m_light;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP
