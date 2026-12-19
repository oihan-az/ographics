#ifndef OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>
#include <omega_editor/rendering/preview_scene.hpp>
#include <omega/core/erased_handle.hpp>
#include <omega_graphics/assets/acquisition/asset_usage_context.hpp>

#include <functional>
#include <optional>
#include <unordered_map>
#include <unordered_set>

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
    using Key = omega::ErasedHandle;
    using Build = std::function<std::optional<PreviewScene>(const Key&)>;
    using Validate = std::function<bool(const Key&)>;
    using Revision = std::function<uint64_t(const Key&)>;
    using SubmitAndWait = std::function<void(omega::AssetUsageContext&&)>;

    RenderedThumbnailCache(omega::GraphicsSystem&, ImGuiLayer&);
    void register_type(std::type_index type, Build build, Validate validate = {}, Revision revision = {});
    std::optional<ImTextureID> get_thumbnail(const Key&, bool priority = false);
    void begin_frame(uint32_t frame_slot);
    // SubmitAndWait must complete the GPU work before returning
    void render_pending(PreviewPipeline&, omega::AssetConsumer, const SubmitAndWait&);
    void clear(PreviewPipeline&);

  private:
    struct Handler
    {
        Build build;
        Validate validate;
        Revision revision;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;
    ThumbnailCache<Key, omega::ErasedHandleHash> m_cache;
    std::unordered_map<std::type_index, Handler> m_handlers;
    std::unordered_set<Key, omega::ErasedHandleHash> m_priority;
    bool valid(const Key&) const;
    uint64_t revision(const Key&) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDERED_THUMBNAIL_CACHE_HPP
