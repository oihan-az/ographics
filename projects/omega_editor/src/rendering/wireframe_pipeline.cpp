#include <omega_editor/rendering/wireframe_pipeline.hpp>
#include <omega_editor/rendering/wireframe_feature.hpp>
#include <orenderer/render_pipeline.hpp>

#include <stdexcept>

namespace omega_editor
{

void WireframePipeline::build(orenderer::RenderPipeline& pipeline, const omega::ScenePipelineDesc& desc)
{
    if (m_wireframe)
        throw std::logic_error("WireframePipeline has already been built");
    m_wireframe = &pipeline.add_feature<WireframeRenderFeature>(desc, "Wireframe");
}

void WireframePipeline::prepare(omega::AssetUsageContext& usage)
{
    m_wireframe->prepare(usage);
}

void WireframePipeline::update(const omega::SceneFrameContext& frame)
{
    m_wireframe->update(frame);
}

omega::ScenePipelineOutput WireframePipeline::output() const
{
    return m_wireframe->output();
}

} // namespace omega_editor
