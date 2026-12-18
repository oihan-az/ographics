#ifndef OMEGA_EDITOR_THUMBNAIL_CACHE_TPP
#define OMEGA_EDITOR_THUMBNAIL_CACHE_TPP

#include <cassert>
#include <utility>

namespace omega_editor
{

template <typename TKey, typename THash>
ThumbnailCache<TKey, THash>::ThumbnailCache(uint32_t frame_count, uint32_t max_thumbnails, uint64_t max_unused_frames)
    : m_frame_count(frame_count), m_max_thumbnails(max_thumbnails), m_max_unused_frames(max_unused_frames)
{
}

template <typename TKey, typename THash> void ThumbnailCache<TKey, THash>::begin_frame(uint32_t frame_index)
{
    assert(frame_index < m_frame_count);

    ++m_frame;

    m_frame_index = frame_index;

    // The engine has already waited for this frame slot
    for (auto& [key, entry] : m_entries)
    {
        if (entry.image)
            entry.image->in_flight[frame_index] = 0;
    }

    for (auto& image : m_retired)
        image->in_flight[frame_index] = 0;

    collect_retired();
}

template <typename TKey, typename THash>
std::optional<ImTextureID> ThumbnailCache<TKey, THash>::get_thumbnail(const TKey& key, uint64_t revision)
{
    Entry& entry = m_entries.try_emplace(key).first->second;

    entry.last_requested = m_frame;

    entry.request_revision(revision);

    if (!entry.image)
        return std::nullopt;

    entry.image->in_flight[m_frame_index] = 1;

    return entry.image->texture_id;
}

template <typename TKey, typename THash>
template <typename TRevision>
void ThumbnailCache<TKey, THash>::refresh_requested_revisions(TRevision&& revision)
{
    for (auto& [key, entry] : m_entries)
    {
        if (entry.last_requested != m_frame)
            continue;

        if (const auto current = revision(key))
            entry.request_revision(*current);
    }
}

template <typename TKey, typename THash> std::vector<TKey> ThumbnailCache<TKey, THash>::pending_requests() const
{
    std::vector<TKey> requests;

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

template <typename TKey, typename THash> void ThumbnailCache<TKey, THash>::mark_unsupported(const TKey& key)
{
    const auto it = m_entries.find(key);
    if (it != m_entries.end())
        it->second.unsupported = true;
}

template <typename TKey, typename THash> bool ThumbnailCache<TKey, THash>::can_evict(const Entry& entry) const
{
    if (entry.last_requested == m_frame)
        return false;

    return !entry.image || !entry.image->is_in_flight();
}

template <typename TKey, typename THash> bool ThumbnailCache<TKey, THash>::evict_one(const TKey& protected_key)
{
    auto candidate = m_entries.end();

    for (auto it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        if (it->first == protected_key)
            continue;

        const Entry& entry = it->second;

        if (!entry.image || !can_evict(entry))
            continue;

        if (candidate == m_entries.end() || entry.last_requested < candidate->second.last_requested)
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

template <typename TKey, typename THash> bool ThumbnailCache<TKey, THash>::make_room(const TKey& protected_key)
{
    while (m_thumbnail_count >= m_max_thumbnails)
    {
        if (!evict_one(protected_key))
            return false;
    }

    return true;
}

template <typename TKey, typename THash>
bool ThumbnailCache<TKey, THash>::publish(const TKey& key, std::unique_ptr<ThumbnailImage>& image,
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

template <typename TKey, typename THash> void ThumbnailCache<TKey, THash>::collect_retired()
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

template <typename TKey, typename THash>
template <typename TIsValid>
void ThumbnailCache<TKey, THash>::collect_unused(TIsValid&& is_valid)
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

template <typename TKey, typename THash> void ThumbnailCache<TKey, THash>::clear()
{
    m_entries.clear();
    m_retired.clear();

    m_thumbnail_count = 0;
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_THUMBNAIL_CACHE_TPP
