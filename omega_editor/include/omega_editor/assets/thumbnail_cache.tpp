#ifndef OMEGA_EDITOR_THUMBNAIL_CACHE_TPP
#define OMEGA_EDITOR_THUMBNAIL_CACHE_TPP

#include <cassert>
#include <utility>

namespace omega_editor
{

template <typename Key, typename Hash>
ThumbnailCache<Key, Hash>::ThumbnailCache(uint32_t frame_count, uint32_t max_thumbnails, uint64_t max_unused_frames)
    : m_frame_count(frame_count), m_max_thumbnails(max_thumbnails), m_max_unused_frames(max_unused_frames)
{
}

template <typename Key, typename Hash> void ThumbnailCache<Key, Hash>::begin_frame(uint32_t frame_index)
{
    assert(frame_index < m_frame_count);

    ++m_frame;

    m_frame_index = frame_index;

    // The engine has already waited for this frame slot.
    for (auto& [key, entry] : m_entries)
    {
        if (entry.image)
            entry.image->in_flight[frame_index] = 0;
    }

    for (auto& image : m_retired)
        image->in_flight[frame_index] = 0;

    collect_retired();
}

template <typename Key, typename Hash>
std::optional<ImTextureID> ThumbnailCache<Key, Hash>::get_thumbnail(const Key& key, uint64_t revision)
{
    Entry& entry = m_entries.try_emplace(key).first->second;

    entry.last_requested = m_frame;

    if (entry.requested_revision != revision)
    {
        entry.requested_revision = revision;
        entry.unsupported = false;
    }

    if (!entry.image)
        return std::nullopt;

    entry.image->in_flight[m_frame_index] = 1;

    return entry.image->texture_id;
}

template <typename Key, typename Hash>
std::vector<Key> ThumbnailCache<Key, Hash>::pending_requests() const
{
    std::vector<Key> requests;

    for (const auto& [key, entry] : m_entries)
    {
        if (entry.last_requested != m_frame || entry.unsupported)
            continue;

        if (entry.image && entry.published_revision == entry.requested_revision)
            continue;

        requests.push_back(key);
    }

    return requests;
}

template <typename Key, typename Hash>
void ThumbnailCache<Key, Hash>::mark_unsupported(const Key& key)
{
    const auto it = m_entries.find(key);

    if (it != m_entries.end())
        it->second.unsupported = true;
}

template <typename Key, typename Hash>
bool ThumbnailCache<Key, Hash>::can_evict(const Entry& entry) const
{
    if (entry.last_requested == m_frame)
        return false;

    return !entry.image || !entry.image->is_in_flight();
}

template <typename Key, typename Hash>
bool ThumbnailCache<Key, Hash>::evict_one(const Key& protected_key)
{
    auto candidate = m_entries.end();

    for (auto it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        if (it->first == protected_key)
            continue;

        const Entry& entry = it->second;

        if (!entry.image || !can_evict(entry))
            continue;

        if (candidate == m_entries.end() ||
            entry.last_requested < candidate->second.last_requested)
        {
            candidate = it;
        }
    }

    if (candidate == m_entries.end())
        return false;

    m_entries.erase(candidate);

    --m_thumbnail_count;

    return true;
}

template <typename Key, typename Hash>
bool ThumbnailCache<Key, Hash>::make_room(const Key& protected_key)
{
    while (m_thumbnail_count >= m_max_thumbnails)
    {
        if (!evict_one(protected_key))
            return false;
    }

    return true;
}

template <typename Key, typename Hash>
bool ThumbnailCache<Key, Hash>::publish(const Key& key, std::unique_ptr<ThumbnailImage>& image,
                                        bool used_in_current_frame, uint64_t revision)
{
    if (!image || !image->texture_id)
        return false;

    assert(image->in_flight.size() == m_frame_count);

    const auto it = m_entries.find(key);

    if (it == m_entries.end())
        return false;

    Entry& entry = it->second;

    // Reject outdated generation results
    if (entry.requested_revision != revision)
        return false;

    const bool replacing = entry.image != nullptr;
    const bool retire_previous = replacing && entry.image->is_in_flight();

    if (!replacing || retire_previous)
    {
        if (!make_room(key))
            return false;
    }

    if (replacing)
    {
        if (retire_previous)
        {
            m_retired.push_back(std::move(entry.image));
        }
        else
        {
            entry.image.reset();

            --m_thumbnail_count;
        }
    }

    if (used_in_current_frame)
        image->in_flight[m_frame_index] = 1;

    entry.image = std::move(image);
    entry.published_revision = revision;
    entry.unsupported = false;

    ++m_thumbnail_count;

    return true;
}

template <typename Key, typename Hash>
void ThumbnailCache<Key, Hash>::collect_retired()
{
    for (auto it = m_retired.begin(); it != m_retired.end();)
    {
        if ((*it)->is_in_flight())
        {
            ++it;
            continue;
        }

        it = m_retired.erase(it);

        --m_thumbnail_count;
    }
}

template <typename Key, typename Hash>
template <typename IsValid>
void ThumbnailCache<Key, Hash>::collect_unused(IsValid&& is_valid)
{
    for (auto it = m_entries.begin(); it != m_entries.end();)
    {
        const Entry& entry = it->second;

        const bool expired = m_frame - entry.last_requested > m_max_unused_frames;
        const bool destroyed = !is_valid(it->first);
        const bool abandoned = !entry.image && entry.last_requested != m_frame;

        if (can_evict(entry) && (expired || destroyed || abandoned))
        {
            if (entry.image)
                --m_thumbnail_count;

            it = m_entries.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

template <typename Key, typename Hash>
void ThumbnailCache<Key, Hash>::clear()
{
    m_entries.clear();
    m_retired.clear();

    m_thumbnail_count = 0;
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_THUMBNAIL_CACHE_TPP