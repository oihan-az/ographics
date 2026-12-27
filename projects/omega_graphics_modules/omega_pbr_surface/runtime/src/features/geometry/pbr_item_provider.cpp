#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>

namespace omega
{
PbrItemProvider make_pbr_item_provider(ComponentSystem& components, TransformSystem& transforms)
{
    return [&components, &transforms](std::vector<RenderItem<PbrOpaqueMaterial>>& items)
    {
        for (Entity entity : components.entities_with<PbrOpaqueRenderable>())
        {
            const auto* renderable = components.get<PbrOpaqueRenderable>(entity);
            if (!renderable)
                continue;

            items.push_back({renderable->mesh, renderable->material, transforms.get_world_matrix(entity)});
        }
    };
}
} // namespace omega
