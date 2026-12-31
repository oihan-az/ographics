#ifndef OMEGA_EDITOR_PREVIEW_RENDERER_HPP
#define OMEGA_EDITOR_PREVIEW_RENDERER_HPP

#include <orenderer/renderer.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace ogfx
{
class CommandBuffer;
class CommandPool;
} // namespace ogfx

namespace omega
{
class GraphicsSystem;
class AssetUsageContext;
} // namespace omega

namespace omega_editor
{

class PreviewPipeline;
class RenderedThumbnailCache;

class PreviewRenderer
{
  public:
    using PipelineFactory = PreviewPipeline& (*)(orenderer::Renderer&, omega::GraphicsSystem&);

    PreviewRenderer(omega::GraphicsSystem& graphics, PipelineFactory create_pipeline);
    ~PreviewRenderer();

    void render_pending(RenderedThumbnailCache& thumbnails);
    void clear(RenderedThumbnailCache& thumbnails);

  private:
    void submit_and_wait(omega::AssetUsageContext&& usage);

    struct FrameResources
    {
        std::unique_ptr<ogfx::CommandPool> command_pool;
        std::unique_ptr<ogfx::CommandBuffer> command_buffer;
    };

    omega::GraphicsSystem& m_graphics;
    orenderer::Renderer m_renderer;
    std::vector<FrameResources> m_frames;
    PreviewPipeline* m_pipeline = nullptr;
    uint64_t m_frame_index = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREVIEW_RENDERER_HPP
