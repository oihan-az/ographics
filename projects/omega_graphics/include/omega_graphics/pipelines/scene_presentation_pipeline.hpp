#ifndef OMEGA_SCENE_PRESENTATION_PIPELINE_HPP
#define OMEGA_SCENE_PRESENTATION_PIPELINE_HPP

#include <omega_graphics/assets/rendering/asset_prepared_pipeline.hpp>
#include <omega_graphics/pipelines/scene_pipeline.hpp>

#include <memory>

namespace omega
{

struct ScenePresentationPipelineDesc
{
    ScenePipelineDesc scene;
    std::unique_ptr<IScenePipeline> scene_pipeline;
};

// Composes a scene pipeline with full-window swapchain presentation
class ScenePresentationPipeline : public AssetPreparedPipeline
{
  public:
    using AssetPreparedPipeline::AssetPreparedPipeline;

    void setup(ScenePresentationPipelineDesc& desc);
    void prepare(AssetUsageContext& usage) override;
    void update(const SceneFrameContext& frame);

  private:
    std::unique_ptr<IScenePipeline> m_scene_pipeline;
};

} // namespace omega

#endif // OMEGA_SCENE_PRESENTATION_PIPELINE_HPP
