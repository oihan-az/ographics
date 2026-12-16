#include <omega/graphics/pipelines/unlit_pipeline/unlit_pipeline.hpp>
#include <omega/graphics/features/geometry/unlit_feature.hpp>
#include <orenderer/render_pipeline.hpp>

#include <stdexcept>

namespace omega
{

void UnlitPipeline::build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc)
{
    if (m_unlit)
        throw std::logic_error("UnlitPipeline has already been built");
    m_unlit = &pipeline.add_feature<UnlitRenderFeature>(desc, "Unlit");
}

void UnlitPipeline::prepare(AssetUsageContext& usage)
{
    m_unlit->prepare(usage);
}

void UnlitPipeline::update(const SceneFrameContext& frame)
{
    m_unlit->update(frame);
}

ScenePipelineOutput UnlitPipeline::output() const
{
    return m_unlit->output();
}

} // namespace omega
