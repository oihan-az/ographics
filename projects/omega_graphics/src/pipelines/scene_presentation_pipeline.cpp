#include <omega_graphics/pipelines/scene_presentation_pipeline.hpp>
#include <omega_graphics/features/presentation/to_swapchain_feature.hpp>

#include <stdexcept>
#include <utility>

namespace omega
{

void ScenePresentationPipeline::setup(ScenePresentationPipelineDesc& desc)
{
    if (m_scene_pipeline || !desc.scene_pipeline)
        throw std::logic_error("ScenePresentationPipeline requires a new scene pipeline");

    m_scene_pipeline = std::move(desc.scene_pipeline);
    m_scene_pipeline->build(*this, desc.scene);

    const auto output = m_scene_pipeline->output();
    if (!output.color.image.is_valid() || !output.color.view.is_valid())
        throw std::logic_error("Scene pipeline did not produce a valid color output");

    ToSwapchainDesc presentation_desc{output.color.image, desc.scene.graphics};
    add_feature<ToSwapchain>(presentation_desc, "To Swapchain");
}

void ScenePresentationPipeline::prepare(AssetUsageContext& usage)
{
    m_scene_pipeline->prepare(usage);
}

void ScenePresentationPipeline::update(const SceneFrameContext& frame)
{
    m_scene_pipeline->update(frame);
}

} // namespace omega
