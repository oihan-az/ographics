#include <omega_editor/rendering/register_preview_providers.hpp>
#include <omega_editor/rendering/providers/mesh_preview_provider.hpp>
#include <omega_editor/rendering/providers/model_preview_provider.hpp>
#include <omega_editor/rendering/providers/pbr_opaque_preview_provider.hpp>

#include <omega/graphics/graphics_system.hpp>

namespace omega_editor
{

void register_preview_providers(RenderedThumbnailCache& cache, omega::GraphicsSystem& graphics,
                                const omega::ModelSystem& models)
{
    register_mesh_preview_provider(cache, graphics.assets());
    register_model_preview_provider(cache, models, graphics.assets());
    register_pbr_opaque_preview_provider(cache, graphics.sphere_mesh());
}

} // namespace omega_editor
