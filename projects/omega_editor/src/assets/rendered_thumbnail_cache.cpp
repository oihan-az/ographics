#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <algorithm>
#include <tuple>
#include <utility>

namespace omega_editor
{
namespace
{
bool key_less(const RenderedThumbnailCache::Key& a, const RenderedThumbnailCache::Key& b)
{
    return std::tie(a.type, a.index, a.generation) < std::tie(b.type, b.index, b.generation);
}
} // namespace

RenderedThumbnailCache::RenderedThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui)
    : m_graphics(graphics), m_imgui(imgui), m_cache(graphics.max_frames_in_flight(), 256, 120)
{
}

void RenderedThumbnailCache::register_type(std::type_index type, Build build, Validate validate, Revision revision)
{
    if (!build)
        return;

    if (!validate)
    {
        validate = [this](const Key& key)
        {
            return m_graphics.assets().inspect(key) != nullptr;
        };
    }

    if (!revision)
    {
        revision = [this](const Key& key)
        {
            return m_graphics.assets().dependency_revision(key);
        };
    }

    m_handlers.insert_or_assign(type, Handler{std::move(build), std::move(validate), std::move(revision)});
}

bool RenderedThumbnailCache::valid(const Key& key) const
{
    const auto it = m_handlers.find(key.type);
    return it != m_handlers.end() && it->second.validate(key);
}

uint64_t RenderedThumbnailCache::revision(const Key& key) const
{
    const auto it = m_handlers.find(key.type);
    if (it == m_handlers.end())
        return 0;

    return it->second.revision(key);
}

std::optional<ImTextureID> RenderedThumbnailCache::get_thumbnail(const Key& key, bool priority)
{
    if (!valid(key))
        return std::nullopt;

    if (priority)
        m_priority.insert(key);

    return m_cache.get_thumbnail(key, revision(key));
}

void RenderedThumbnailCache::begin_frame(uint32_t frame_slot)
{
    m_cache.begin_frame(frame_slot);
    m_priority.clear();

    m_cache.collect_unused([this](const Key& key) { return valid(key); });
}

void RenderedThumbnailCache::render_pending(PreviewPipeline& pipeline, omega::AssetConsumer consumer,
                                            const SubmitAndWait& submit_and_wait)
{
    pipeline.set_copy_target(nullptr);

    // UI editing may change an asset after its thumbnail was requested
    m_cache.refresh_requested_revisions(
        [this](const Key& key) -> std::optional<uint64_t>
        {
            if (!valid(key))
                return std::nullopt;

            return revision(key);
        });

    auto requests = m_cache.pending_requests();
    std::erase_if(requests, [&](const Key& key) { return !valid(key); });

    // Process every requested interactive preview before background thumbnails
    std::sort(requests.begin(), requests.end(),
              [this](const Key& a, const Key& b)
              {
                  const bool a_priority = m_priority.contains(a);
                  const bool b_priority = m_priority.contains(b);

                  if (a_priority != b_priority)
                      return a_priority;

                  return key_less(a, b);
              });

    // Attempt each request once; unavailable assets remain pending for later frames
    for (const Key& key : requests)
    {
        const uint64_t content = revision(key);
        const auto scene = m_handlers.at(key.type).build(key);
        if (!scene || !pipeline.set_scene(*scene))
        {
            m_cache.mark_unsupported(key);
            continue;
        }

        omega::AssetUsageContext usage{consumer};
        const auto priority =
            m_priority.contains(key) ? omega::AssetPriority::Interactive : omega::AssetPriority::Background;

        if (!pipeline.prepare_preview(usage, priority))
            continue;

        const auto extent = pipeline.extent();
        auto image =
            create_thumbnail_image(m_graphics, m_imgui, {extent.width, extent.height, pipeline.output_format()});
        if (!image)
            continue;

        pipeline.set_copy_target(image->image.get());
        try
        {
            submit_and_wait(std::move(usage));
        }
        catch (...)
        {
            pipeline.set_copy_target(nullptr);
            throw;
        }

        const bool copied = pipeline.copy_recorded();
        pipeline.set_copy_target(nullptr);

        if (copied && valid(key) && revision(key) == content)
            m_cache.publish(key, image, false, content);
    }
}

void RenderedThumbnailCache::clear(PreviewPipeline& pipeline)
{
    pipeline.set_copy_target(nullptr);
    m_cache.clear();
    m_priority.clear();
}

} // namespace omega_editor
