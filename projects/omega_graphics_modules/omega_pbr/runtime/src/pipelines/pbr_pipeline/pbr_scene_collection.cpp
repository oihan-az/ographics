#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>

namespace omega
{

void PbrGpuScene::collect(const ComponentSystem& components, TransformSystem& transforms, GraphicsAssetSystem& assets,
                          AssetUsageContext& usage, AssetRequest request)
{
    clear();

    GraphicsAssetSystem::MaterialBatch materials(assets, usage, request);

    const auto layout = standard_vertex_layout();

    auto acquire_mesh = [&](MeshHandle mesh) -> AssetAcquisition<GpuMeshDrawData>
    {
        const auto* metadata = assets.metadata(mesh);

        if (!metadata || !same_layout(metadata->vertex_input, layout))
        {
            return {};
        }

        return assets.acquire(mesh, usage, request);
    };

    components.for_each_derived<OpaqueRenderable>(
        [&](Entity entity, const OpaqueRenderable& renderable)
        {
            const auto* surface = dynamic_cast<const PbrOpaqueRenderable*>(&renderable);

            const bool casts = components.has<ShadowCaster>(entity);

            if (!surface && !casts)
                return;

            const auto* geometry = geometries.resolve(renderable.mesh, acquire_mesh);

            if (!geometry)
                return;

            const auto* material = surface ? &materials.acquire(surface->material) : nullptr;

            const auto* caster = casts ? &materials.acquire(renderable.opaque_material(assets)) : nullptr;

            add_renderable(transforms.get_world_matrix(entity), *geometry, material, caster);
        });
}

} // namespace omega
