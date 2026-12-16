#ifndef OMEGA_UNLIT_PIPELINE_HPP
#define OMEGA_UNLIT_PIPELINE_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>

namespace omega
{

class UnlitRenderFeature;

class UnlitPipeline : public IScenePipeline
{
  public:
    void build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc) override;
    void prepare(AssetUsageContext& usage) override;
    void update(const SceneFrameContext& frame) override;
    ScenePipelineOutput output() const override;

  private:
    UnlitRenderFeature* m_unlit = nullptr;
};

} // namespace omega

#endif // OMEGA_UNLIT_PIPELINE_HPP
