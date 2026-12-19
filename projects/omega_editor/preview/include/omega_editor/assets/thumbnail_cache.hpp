#ifndef OMEGA_EDITOR_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_image.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace omega_editor
{

template <typename TKey, typename THash = std::hash<TKey>> class ThumbnailCache
{
  public:
    ThumbnailCache(uint32_t frame_count, uint32_t max_thumbnails, uint64_t max_unused_frames);

    void begin_frame(uint32_t frame_index);

    std::optional<ImTextureID> get_thumbnail(const TKey& key, uint64_t revision = 0);

    // Refresh only entries requested during the current frame
    template <typename TRevision> void refresh_requested_revisions(TRevision&& revision);

    std::vector<TKey> pending_requests() const;

    void mark_unsupported(const TKey& key);

    bool make_room(const TKey& protected_key);

    bool publish(const TKey& key, std::unique_ptr<ThumbnailImage>& image, bool used_in_current_frame = false,
                 uint64_t revision = 0);

    template <typename TIsValid> void collect_unused(TIsValid&& is_valid);

    void clear();

  private:
    struct Entry
    {
        uint64_t last_requested = 0;

        uint64_t requested_revision = 0;
        uint64_t published_revision = 0;

        bool unsupported = false;

        std::unique_ptr<ThumbnailImage> image;

        void request_revision(uint64_t revision)
        {
            if (requested_revision != revision)
            {
                requested_revision = revision;
                unsupported = false;
            }
        }
    };

    uint32_t m_frame_count;

    uint32_t m_max_thumbnails;
    uint64_t m_max_unused_frames;

    uint64_t m_frame = 0;
    uint32_t m_frame_index = 0;

    uint32_t m_thumbnail_count = 0;

    std::unordered_map<TKey, Entry, THash> m_entries;

    std::vector<std::unique_ptr<ThumbnailImage>> m_retired;

    bool can_evict(const Entry& entry) const;
    bool evict_one(const TKey& protected_key);

    void collect_retired();
};

} // namespace omega_editor

#include <omega_editor/assets/thumbnail_cache.tpp>

#endif // OMEGA_EDITOR_THUMBNAIL_CACHE_HPP
