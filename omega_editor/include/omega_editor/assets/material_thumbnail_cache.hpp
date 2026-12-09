#ifndef OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>
#include <omega_editor/widgets/asset_browser.hpp>

#include <omega/material/material_handle.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace omega
{

class GraphicsSystem;
class MaterialSystem;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;
class PreviewPipeline;

class MaterialThumbnailCache
{
  public:
    using Key = widgets::AssetBrowserKey;
    using Hash = widgets::AssetBrowserKeyHash;

    MaterialThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui);

    template <typename T>
    void register_material(std::function<void(PreviewPipeline&, omega::MaterialHandle<T>)> select);

    void begin_frame(uint32_t frame_index);

    std::optional<ImTextureID> get_thumbnail(const Key& material, bool priority = false);

    void prepare_render(PreviewPipeline& pipeline);
    void finish_render(PreviewPipeline& pipeline, uint32_t frame_index);

    void clear(PreviewPipeline& pipeline);

  private:
    static constexpr uint32_t max_thumbnails = 128;
    static constexpr uint64_t max_unused_frames = 120;

    struct MaterialPreviewHandler
    {
        std::function<bool(const Key&, const omega::MaterialSystem&)> has;

        std::function<void(PreviewPipeline&, const Key*)> select;
    };

    struct Request
    {
        Key material;
        uint64_t revision = 0;
    };

    struct PendingThumbnail
    {
        Request request;

        std::unique_ptr<ThumbnailImage> image;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;

    ThumbnailCache<Key, Hash> m_cache;

    std::unordered_map<std::type_index, MaterialPreviewHandler> m_handlers;

    std::vector<std::optional<PendingThumbnail>> m_pending;

    std::optional<Request> m_request;
    std::optional<Key> m_priority;

    std::optional<Key> m_active_material;

    std::unique_ptr<ThumbnailImage> m_target;

    bool is_valid(const Key& material) const;
    bool is_pending(const Key& material) const;

    std::optional<Key> select_request() const;

    void set_preview_material(PreviewPipeline& pipeline, const std::optional<Key>& material);

    void complete_thumbnail(uint32_t frame_index);
};

} // namespace omega_editor

#include <omega_editor/assets/material_thumbnail_cache.tpp>

#endif // OMEGA_EDITOR_MATERIAL_THUMBNAIL_CACHE_HPP