#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <algorithm>
#include <cassert>
#include <tuple>
#include <utility>

namespace omega_editor
{
namespace
{
bool key_less(const widgets::AssetBrowserKey& a, const widgets::AssetBrowserKey& b)
{
    return std::tie(a.type, a.index, a.generation) < std::tie(b.type, b.index, b.generation);
}
} // namespace

RenderedThumbnailCache::RenderedThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui)
    : m_graphics(graphics),
      m_imgui(imgui),
      m_cache(graphics.max_frames_in_flight(), 256, 120),
      m_pending(graphics.max_frames_in_flight())
{
}

void RenderedThumbnailCache::register_type(std::type_index type, Configure configure, Validate validate,
                                           Revision revision)
{
    if (!configure)
        return;

    if (!validate)
    {
        validate = [this](const Key& key)
        {
            return m_graphics.assets().inspect(omega::AssetId{key.type, key.index, key.generation}) != nullptr;
        };
    }

    if (!revision)
    {
        revision = [this](const Key& key)
        {
            return m_graphics.assets().dependency_revision({key.type, key.index, key.generation});
        };
    }

    m_handlers.insert_or_assign(type, Handler{std::move(configure), std::move(validate), std::move(revision)});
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

bool RenderedThumbnailCache::pending(const Key& key) const
{
    return std::any_of(m_pending.begin(), m_pending.end(), [&](const auto& job) { return job && job->key == key; });
}

std::optional<ImTextureID> RenderedThumbnailCache::get_thumbnail(const Key& key, bool priority)
{
    if (!valid(key))
        return std::nullopt;

    if (priority)
        m_priority = key;

    return m_cache.get_thumbnail(key, revision(key));
}

void RenderedThumbnailCache::begin_frame(uint32_t frame_slot)
{
    m_cache.begin_frame(frame_slot);
    auto& job = m_pending.at(frame_slot);
    if (job && valid(job->key) && revision(job->key) == job->revision)
        m_cache.publish(job->key, job->image, false, job->revision);

    job.reset();
    m_priority.reset();

    m_cache.collect_unused([this](const Key& key) { return valid(key); });
}

bool RenderedThumbnailCache::prepare_render(PreviewPipeline& pipeline, omega::AssetUsageContext& usage)
{
    assert(!m_prepared);
    pipeline.set_copy_target(nullptr);

    auto requests = m_cache.pending_requests();
    std::erase_if(requests, [&](const Key& key) { return !valid(key) || pending(key); });
    std::sort(requests.begin(), requests.end(), key_less);
    if (m_cursor)
        std::rotate(requests.begin(), std::upper_bound(requests.begin(), requests.end(), *m_cursor, key_less),
                    requests.end());

    // Interactive work gets first attempt, but cannot block the queue if it
    // is waiting for geometry or textures
    // Bound preparation work per frame
    const auto attempt = [&](const Key& key, bool priority)
    {
        const uint64_t content = revision(key);
        if (!m_handlers.at(key.type).configure(pipeline, key))
        {
            m_cache.mark_unsupported(key);
            return false;
        }

        omega::AssetUsageContext candidate{usage.consumer()};
        if (!pipeline.prepare_preview(candidate,
                                      priority ? omega::AssetPriority::Interactive : omega::AssetPriority::Background))
            return false;

        const auto extent = pipeline.extent();
        auto image =
            create_thumbnail_image(m_graphics, m_imgui, {extent.width, extent.height, ogfx::Format::RGBA16_FLOAT});
        if (!image)
            return false;

        m_prepared.emplace(Pending{key, content, std::move(image)});
        pipeline.set_copy_target(m_prepared->image->image.get());
        usage = std::move(candidate);
        return true;
    };

    if (m_priority && std::find(requests.begin(), requests.end(), *m_priority) != requests.end())
    {
        if (attempt(*m_priority, true))
            return true;
        std::erase(requests, *m_priority);
    }

    uint32_t attempts = 0;
    for (const Key& key : requests)
    {
        if (attempts++ >= 16)
            break;
        m_cursor = key;

        if (attempt(key, false))
            return true;
    }
    return false;
}

void RenderedThumbnailCache::finish_render(PreviewPipeline& pipeline, uint32_t frame_slot)
{
    assert(m_prepared && !m_pending.at(frame_slot));
    const bool copied = pipeline.copy_recorded();
    pipeline.set_copy_target(nullptr);
    if (copied)
        m_pending.at(frame_slot) = std::move(m_prepared);

    m_prepared.reset();
}

void RenderedThumbnailCache::clear(PreviewPipeline& pipeline)
{
    pipeline.set_copy_target(nullptr);
    m_prepared.reset();
    for (auto& job : m_pending)
        job.reset();

    m_cache.clear();
    m_priority.reset();
    m_cursor.reset();
}
} // namespace omega_editor
