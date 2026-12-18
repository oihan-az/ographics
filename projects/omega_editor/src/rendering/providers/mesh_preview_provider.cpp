#include <omega_editor/rendering/providers/mesh_preview_provider.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>

namespace omega_editor
{

void register_mesh_preview_provider(RenderedThumbnailCache& cache, const omega::GraphicsAssetSystem& assets)
{
    cache.register_type(typeid(omega::MeshHandle),
                        [&assets](const RenderedThumbnailCache::Key& key) -> std::optional<PreviewScene>
                        {
                            const omega::MeshHandle mesh{key.index, key.generation};
                            const auto* metadata = assets.metadata(mesh);
                            if (!metadata || !metadata->bounds || !metadata->vertex_count)
                                return std::nullopt;

                            PreviewScene scene{{{mesh, std::nullopt, omega::Matrix4{1.0f}}}};
                            if (!normalize_preview_scene(scene, *metadata->bounds))
                                return std::nullopt;

                            return scene;
                        });
}

} // namespace omega_editor
