#ifndef OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>

#include <omega/texture/texture_handle.hpp>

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

    void record_uploads(ogfx::CommandBuffer& cmd, uint32_t frame_index);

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

    struct FrameResources
    {
        std::vector<std::unique_ptr<ogfx::Buffer>> staging_buffers;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;

    ThumbnailCache<ThumbnailKey, ThumbnailKeyHash> m_cache;

    std::vector<FrameResources> m_frames;

    bool generate_thumbnail(const omega::TextureAsset& asset, uint32_t array_layer, ThumbnailData& thumbnail) const;

    bool upload_thumbnail(ogfx::CommandBuffer& cmd, uint32_t frame_index, const ThumbnailData& thumbnail,
                          const ThumbnailKey& key);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_THUMBNAIL_CACHE_HPP