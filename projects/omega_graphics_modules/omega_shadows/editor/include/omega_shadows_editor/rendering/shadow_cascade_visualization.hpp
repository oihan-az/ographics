#ifndef OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP
#define OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <omega_shadows/resources/shadow_debug_resources.hpp>
#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>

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

namespace omega
{
class ShadowMapGen;
} // namespace omega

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
    const omega::ShadowMapGen* generator;
};

class ShadowCascadeVisualization : public orenderer::IRenderFeature
{
  public:
    explicit ShadowCascadeVisualization(const ShadowCascadeVisualizationDesc& desc);

    void build(orenderer::RenderFeatureContext& ctx) override;
    void on_swapchain_recreated(orenderer::RenderFeatureContext& ctx) override;

    enum class Mode : uint32_t
    {
        Off,
        Cascades,
        UV,
        Depth,
        Atlas
    };
    void select(Mode mode, bool enabled);
    void draw_settings();

  private:
    orendergraph::ResourceWriteDesc image_descriptors() const;
    struct Choice
    {
        omega::Entity entity;
        uint32_t kind;
    };
    template <class Visit> bool visit_lights(const uint32_t* counts, Visit visit) const;
    std::optional<Choice> resolve(const uint32_t* counts, uint32_t& index);
    void execute(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context);

    ShadowCascadeVisualizationDesc m_desc;
    orendergraph::RenderGraphNode<orendergraph::ComputeContext>* m_node = nullptr;
    Mode m_mode = Mode::Off;
    std::optional<Choice> m_light;
    int m_slice = 0;
    float m_gain = 1.f;
    bool m_linear = true;
    bool m_whole_page = false;
    uint32_t m_page = 0;
    void depth_controls();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SHADOW_CASCADE_VISUALIZATION_HPP
