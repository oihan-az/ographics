#include <omega_pbr_surface_editor/rendering/providers/pbr_opaque_preview_provider.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>

#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>
#include <omega_graphics/material/material_handle.hpp>

namespace omega_editor
{

void register_pbr_opaque_preview_provider(RenderedThumbnailCache& cache, omega::MeshHandle sphere)
{
    cache.register_type(typeid(omega::MaterialHandle<omega::PbrOpaqueMaterial>),
                        [sphere](const RenderedThumbnailCache::Key& key) -> std::optional<PreviewScene>
                        { return PreviewScene{{{sphere, key, omega::Matrix4{1.0f}}}}; });
}

} // namespace omega_editor
