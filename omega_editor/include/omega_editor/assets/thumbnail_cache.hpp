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

template <typename Key, typename Hash = std::hash<Key>> class ThumbnailCache
{
  public:
    ThumbnailCache(uint32_t frame_count, uint32_t max_thumbnails, uint64_t max_unused_frames);

    void begin_frame(uint32_t frame_index);

    std::optional<ImTextureID> get_thumbnail(const Key& key, uint64_t revision = 0);

    std::vector<Key> pending_requests() const;

    void mark_unsupported(const Key& key);

    bool make_room(const Key& protected_key);

    bool publish(const Key& key, std::unique_ptr<ThumbnailImage>& image, bool used_in_current_frame = false,
                 uint64_t revision = 0);

    template <typename IsValid> void collect_unused(IsValid&& is_valid);

    void clear();

  private:
    struct Entry
    {
        uint64_t last_requested = 0;

        uint64_t requested_revision = 0;
        uint64_t published_revision = 0;

        bool unsupported = false;

        std::unique_ptr<ThumbnailImage> image;
    };

    uint32_t m_frame_count;

    uint32_t m_max_thumbnails;
    uint64_t m_max_unused_frames;

    uint64_t m_frame = 0;
    uint32_t m_frame_index = 0;

    uint32_t m_thumbnail_count = 0;

    std::unordered_map<Key, Entry, Hash> m_entries;

    std::vector<std::unique_ptr<ThumbnailImage>> m_retired;

    bool can_evict(const Entry& entry) const;
    bool evict_one(const Key& protected_key);

    void collect_retired();
};

} // namespace omega_editor

#include <omega_editor/assets/thumbnail_cache.tpp>

#endif // OMEGA_EDITOR_THUMBNAIL_CACHE_HPP
