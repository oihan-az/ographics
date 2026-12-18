#ifndef OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>
#include <omega_editor/rendering/preview_scene.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/graphics/assets/acquisition/asset_usage_context.hpp>

#include <functional>
#include <optional>
#include <unordered_map>

namespace omega
{

class GraphicsSystem;

} // namespace omega

namespace omega_editor
{

class PreviewPipeline;
class ImGuiLayer;

class RenderedThumbnailCache
{
  public:
    using Key = omega::AssetId;
    using Build = std::function<std::optional<PreviewScene>(const Key&)>;
    using Validate = std::function<bool(const Key&)>;
    using Revision = std::function<uint64_t(const Key&)>;

    RenderedThumbnailCache(omega::GraphicsSystem&, ImGuiLayer&);
    void register_type(std::type_index type, Build build, Validate validate = {}, Revision revision = {});
    std::optional<ImTextureID> get_thumbnail(const Key&, bool priority = false);
    void begin_frame(uint32_t frame_slot);
    bool prepare_render(PreviewPipeline&, omega::AssetUsageContext&);
    void finish_render(PreviewPipeline&, uint32_t frame_slot);
    void clear(PreviewPipeline&);

  private:
    struct Handler
    {
        Build build;
        Validate validate;
        Revision revision;
    };

    struct Pending
    {
        Key key;
        uint64_t revision;
        std::unique_ptr<ThumbnailImage> image;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;
    ThumbnailCache<Key, omega::AssetIdHash> m_cache;
    std::unordered_map<std::type_index, Handler> m_handlers;
    std::vector<std::optional<Pending>> m_pending;
    std::optional<Pending> m_prepared;
    std::optional<Key> m_priority;
    std::optional<Key> m_cursor;
    bool valid(const Key&) const;
    bool pending(const Key&) const;
    uint64_t revision(const Key&) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP
