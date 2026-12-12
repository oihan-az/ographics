#ifndef OMEGA_EDITOR_MESH_THUMBNAIL_CACHE_HPP
#define OMEGA_EDITOR_MESH_THUMBNAIL_CACHE_HPP

#include <omega_editor/assets/thumbnail_cache.hpp>

#include <omega/material/material_handle.hpp>
#include <omega/mesh/mesh_handle.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_set>
#include <vector>

namespace omega
{

class GraphicsSystem;

struct PbrOpaqueMaterial;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;
class PreviewPipeline;

class MeshThumbnailCache
{
  public:
    using Key = omega::MeshHandle;

    struct Hash
    {
        std::size_t operator()(const Key& key) const
        {
            const uint64_t value = (uint64_t(key.generation) << 32) | uint64_t(key.index);

            return std::hash<uint64_t>{}(value);
        }
    };

    using PreviewMaterial = omega::MaterialHandle<omega::PbrOpaqueMaterial>;

    MeshThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui, PreviewMaterial preview_material);

    void begin_frame(uint32_t frame_index);

    std::optional<ImTextureID> get_thumbnail(Key mesh, bool priority = false);

    bool prepare_render(PreviewPipeline& pipeline);

    void finish_render(PreviewPipeline& pipeline, uint32_t frame_index);

    void clear(PreviewPipeline& pipeline);

  private:
    static constexpr uint32_t max_thumbnails = 128;

    static constexpr uint64_t max_unused_frames = 120;

    static constexpr uint64_t mesh_revision = 0;

    struct PendingThumbnail
    {
        Key mesh;

        std::unique_ptr<ThumbnailImage> image;
    };

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;

    PreviewMaterial m_preview_material;

    ThumbnailCache<Key, Hash> m_cache;

    std::vector<std::optional<PendingThumbnail>> m_pending;

    std::optional<Key> m_request;
    std::optional<Key> m_priority;

    std::unique_ptr<ThumbnailImage> m_target;

    std::unordered_set<Key, Hash> m_unsupported;

    bool is_valid(Key mesh) const;

    bool is_pending(Key mesh) const;

    std::optional<Key> select_request();

    void complete_thumbnail(uint32_t frame_index);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_THUMBNAIL_CACHE_HPP