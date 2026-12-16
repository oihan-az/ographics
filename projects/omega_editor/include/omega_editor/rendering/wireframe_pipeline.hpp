#ifndef OMEGA_EDITOR_WIREFRAME_PIPELINE_HPP
#define OMEGA_EDITOR_WIREFRAME_PIPELINE_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>

namespace omega_editor
{

class WireframeRenderFeature;

class WireframePipeline : public omega::IScenePipeline
{
  public:
    void build(orenderer::RenderPipeline& pipeline, const omega::ScenePipelineDesc& desc) override;
    void prepare(omega::AssetUsageContext& usage) override;
    void update(const omega::SceneFrameContext& frame) override;
    omega::ScenePipelineOutput output() const override;

  private:
    WireframeRenderFeature* m_wireframe = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_WIREFRAME_PIPELINE_HPP
