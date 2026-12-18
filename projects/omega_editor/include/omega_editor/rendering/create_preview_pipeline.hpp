#ifndef OMEGA_EDITOR_CREATE_PREVIEW_PIPELINE_HPP
#define OMEGA_EDITOR_CREATE_PREVIEW_PIPELINE_HPP

namespace omega
{
class GraphicsSystem;
} // namespace omega

namespace orenderer
{
class Renderer;
} // namespace orenderer

namespace omega_editor
{

class PreviewPipeline;

PreviewPipeline& create_preview_pipeline(orenderer::Renderer& renderer, omega::GraphicsSystem& graphics);

} // namespace omega_editor

#endif // OMEGA_EDITOR_CREATE_PREVIEW_PIPELINE_HPP
