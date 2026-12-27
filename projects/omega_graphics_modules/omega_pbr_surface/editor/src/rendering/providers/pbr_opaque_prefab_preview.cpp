#include <omega_pbr_surface_editor/rendering/providers/pbr_opaque_prefab_preview.hpp>
#include <omega_editor/rendering/prefab_preview_registry.hpp>

#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>

namespace omega_editor
{

void register_pbr_opaque_prefab_preview(PrefabPreviewRegistry& registry)
{
    registry.register_component<omega::PbrOpaqueRenderable>(
        [](const omega::PbrOpaqueRenderable& value, const omega::Matrix4& world, PreviewScene& scene)
        {
            if (value.mesh.is_valid() && value.material.is_valid())
                scene.items.push_back({value.mesh, omega::ErasedHandle::from(value.material), world});
        });
}

} // namespace omega_editor
