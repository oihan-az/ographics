#ifndef OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>

#include <omega_graphics/texture/texture_handle.hpp>
#include <omega_graphics/assets/lifetime/gpu_submission_tracker.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace ogfx
{

class Buffer;
class CommandBuffer;

} // namespace ogfx

namespace omega
{

class GraphicsSystem;
struct TextureAsset;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;

class TextureThumbnailCache
{
  public:
    TextureThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui);
    ~TextureThumbnailCache();

    void begin_frame(uint32_t frame_index);

    std::optional<ImTextureID> get_thumbnail(omega::TextureHandle texture, uint32_t array_layer = 0);

    void request_payloads();
    void update();

    void clear();

  private:
    static constexpr uint32_t thumbnail_resolution = 128;
    static constexpr uint32_t max_thumbnails = 256;
    static constexpr uint32_t max_uploads_per_frame = 4;
    static constexpr uint64_t max_unused_frames = 120;

    struct ThumbnailKey
    {
        omega::TextureHandle texture;
        uint32_t array_layer = 0;

        bool operator==(const ThumbnailKey&) const = default;
    };

    struct ThumbnailKeyHash
    {
        size_t operator()(const ThumbnailKey& key) const
        {
            size_t hash = omega::TextureHandleHash{}(key.texture);
            hash ^= std::hash<uint32_t>{}(key.array_layer) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
            return hash;
        }
    };

    struct ThumbnailData
    {
        uint32_t width = 0;
        uint32_t height = 0;

        std::vector<uint8_t> pixels;
    };

    struct PendingThumbnail
    {
        ThumbnailKey key;
        uint64_t revision;
        std::unique_ptr<ThumbnailImage> image;
        omega::GpuSubmissionTracker::Token submission;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;

    ThumbnailCache<ThumbnailKey, ThumbnailKeyHash> m_cache;

    std::vector<PendingThumbnail> m_pending;

    bool generate_thumbnail(const omega::TextureAsset& asset, uint32_t array_layer, ThumbnailData& thumbnail) const;

    bool upload_thumbnail(const ThumbnailData&, const ThumbnailKey&, uint64_t revision);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP
