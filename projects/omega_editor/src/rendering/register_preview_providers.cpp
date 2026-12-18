#include <omega_editor/rendering/register_preview_providers.hpp>
#include <omega_editor/rendering/providers/mesh_preview_provider.hpp>
#include <omega_editor/rendering/providers/model_preview_provider.hpp>
#include <omega_editor/rendering/providers/pbr_opaque_preview_provider.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega_editor/rendering/prefab_preview_registry.hpp>
#include <omega_editor/rendering/providers/prefab_preview_provider.hpp>
#include <omega_editor/rendering/providers/pbr_opaque_prefab_preview.hpp>

namespace omega_editor
{

void register_preview_providers(RenderedThumbnailCache& cache, omega::GraphicsSystem& graphics,
                                const omega::ModelSystem& models, const omega::PrefabSystem& prefabs,
                                const omega::ComponentSerializationRegistry& serializers)
{
    register_mesh_preview_provider(cache, graphics.assets());
    register_model_preview_provider(cache, models, graphics.assets());
    PrefabPreviewRegistry prefab_components;
    register_pbr_opaque_prefab_preview(prefab_components);
    register_prefab_preview_provider(cache, prefabs, graphics.assets(), serializers, std::move(prefab_components));
    register_pbr_opaque_preview_provider(cache, graphics.sphere_mesh());
}

} // namespace omega_editor
