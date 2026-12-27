#include <omega_pbr_surface_editor/rendering/create_preview_pipeline.hpp>
#include <omega_pbr_surface_editor/rendering/pipelines/pbr_preview_pipeline.hpp>

#include <orenderer/renderer.hpp>

namespace omega_editor
{

PreviewPipeline& create_preview_pipeline(orenderer::Renderer& renderer, omega::GraphicsSystem& graphics)
{
    auto& pipeline = renderer.create_pipeline<PbrPreviewPipeline>();
    renderer.set_active_pipeline(static_cast<uint32_t>(renderer.pipeline_count() - 1));

    PbrPreviewPipelineDesc desc{graphics};
    renderer.setup<PbrPreviewPipeline>(desc);
    renderer.compile();
    return pipeline;
}

} // namespace omega_editor
