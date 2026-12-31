#include <omega_editor/rendering/preview_renderer.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/preview_pipeline.hpp>

#include <omega_graphics/graphics_system.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/command_pool.hpp>
#include <ogfx/queue.hpp>

#include <utility>

namespace omega_editor
{

PreviewRenderer::PreviewRenderer(omega::GraphicsSystem& graphics, PipelineFactory create_pipeline)
    : m_graphics(graphics),
      m_renderer(graphics.physical_device(), graphics.device(), graphics.resource_allocator()),
      m_frames(graphics.max_frames_in_flight())
{
    auto& device = graphics.device();
    auto& queue = device.queue(ogfx::QueueType::Graphics);

    ogfx::CommandPoolDesc pool_desc{};
    pool_desc.transient = false;
    pool_desc.resettable = true;

    for (auto& frame : m_frames)
    {
        frame.command_pool = std::make_unique<ogfx::CommandPool>(device, queue, pool_desc);
        frame.command_buffer = std::make_unique<ogfx::CommandBuffer>(*frame.command_pool);
    }

    m_pipeline = &create_pipeline(m_renderer, graphics);

    // Bake persistent resources before any thumbnail is requested. No assets are drawn or copied
    if (m_pipeline->needs_warmup())
        submit_and_wait(omega::AssetUsageContext{typeid(AssetConsumer)});
}

PreviewRenderer::~PreviewRenderer() = default;

void PreviewRenderer::submit_and_wait(omega::AssetUsageContext&& usage)
{
    const uint32_t frame_slot = m_graphics.current_frame();
    auto& frame = m_frames.at(frame_slot);
    m_renderer.execute(*frame.command_buffer, frame_slot, m_frame_index);

    ogfx::SubmitDesc submit{};
    submit.command_buffers.push_back(frame.command_buffer.get());
    const auto token = m_graphics.submissions().submit(m_graphics.device().queue(ogfx::QueueType::Graphics),
                                                       std::move(submit), std::move(usage));

    // The preview pipeline and command buffer are reused for the next request
    m_graphics.submissions().wait(token);
    ++m_frame_index;
}

void PreviewRenderer::render_pending(RenderedThumbnailCache& thumbnails)
{
    thumbnails.render_pending(*m_pipeline, typeid(AssetConsumer),
                              [this](omega::AssetUsageContext&& usage) { submit_and_wait(std::move(usage)); });
}

void PreviewRenderer::clear(RenderedThumbnailCache& thumbnails)
{
    thumbnails.clear(*m_pipeline);
}

} // namespace omega_editor
