#include <omega_editor/rendering/register_viewport_pipelines.hpp>
#include <omega_editor/rendering/viewport_mesh_feature.hpp>

#include <omega_graphics/pipelines/scene_pipeline_registry.hpp>
#include <orenderer/render_pipeline.hpp>

#include <memory>
#include <stdexcept>

namespace omega_editor
{

namespace
{

class ViewportMeshPipeline final : public omega::IScenePipeline
{
  public:
    explicit ViewportMeshPipeline(ViewportMeshMode mode) : m_mode(mode) {}

    void build(orenderer::RenderPipeline& pipeline, const omega::ScenePipelineDesc& desc) override
    {
        if (m_feature)
            throw std::logic_error("Viewport mesh pipeline has already been built");

        m_feature = &pipeline.add_feature<ViewportMeshRenderFeature>(
            ViewportMeshFeatureDesc{desc, m_mode}, m_mode == ViewportMeshMode::Unlit ? "Unlit" : "Wireframe");
    }

    void prepare(omega::AssetUsageContext& usage) override { m_feature->prepare(usage); }
    void update(const omega::SceneFrameContext& frame) override { m_feature->update(frame); }
    omega::ScenePipelineOutput output() const override { return m_feature->output(); }

  private:
    ViewportMeshMode m_mode;
    ViewportMeshRenderFeature* m_feature = nullptr;
};

} // namespace

void register_viewport_pipelines(omega::ScenePipelineRegistry& pipelines, bool wireframe_supported)
{
    pipelines.register_pipeline("unlit", "Unlit", []() -> std::unique_ptr<omega::IScenePipeline>
                                { return std::make_unique<ViewportMeshPipeline>(ViewportMeshMode::Unlit); });
    if (wireframe_supported)
    {
        pipelines.register_pipeline("wireframe", "Wireframe", []() -> std::unique_ptr<omega::IScenePipeline>
                                    { return std::make_unique<ViewportMeshPipeline>(ViewportMeshMode::Wireframe); });
    }
}

} // namespace omega_editor
