#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>

#include <algorithm>

namespace omega
{

namespace
{

struct PbrLayoutSupport
{
    bool opaque;
    bool shadow;
};

PbrLayoutSupport pbr_layout_support(const ogfx::VertexInputStateDesc& input, const ogfx::VertexInputStateDesc& standard)
{
    // Match shader locations and formats independently of the physical stream layout
    PbrLayoutSupport result{true, true};
    for (const auto& required : standard.attributes)
    {
        const auto matches = [&](const auto& attribute)
        {
            return attribute.location == required.location && attribute.format == required.format;
        };
        if (std::none_of(input.attributes.begin(), input.attributes.end(), matches))
        {
            result.opaque = false;
            if (required.location == 0 || required.location == 1)
                result.shadow = false;
        }
    }
    return result;
}

} // namespace

void PbrGpuScene::collect(const ComponentSystem& components, TransformSystem& transforms, GraphicsAssetSystem& assets,
                          AssetUsageContext& usage, AssetRequest request)
{
    clear();

    GraphicsAssetSystem::MaterialBatch materials(assets, usage, request);

    const auto standard = standard_vertex_layout();
    std::vector<PbrLayoutSupport> support;

    auto acquire_mesh = [&](MeshHandle mesh) -> GpuSceneGeometryTable::Source
    {
        const auto* metadata = assets.metadata(mesh);
        if (!metadata)
        {
            return {};
        }

        const auto result = assets.acquire(mesh, usage, request);
        return {result.view, &metadata->vertex_input};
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

            const auto layout = geometry->layout_index;
            if (layout == support.size())
                support.push_back(pbr_layout_support(geometries.layout(layout), standard));

            const bool shade = surface && support[layout].opaque;
            const bool shadow = casts && support[layout].shadow;
            if (!shade && !shadow)
                return;

            const auto* material = shade ? &materials.acquire(surface->material) : nullptr;

            const auto* caster = shadow ? &materials.acquire(renderable.opaque_material(assets)) : nullptr;

            add_renderable(transforms.get_world_matrix(entity), *geometry, material, caster);
        });
}

} // namespace omega
