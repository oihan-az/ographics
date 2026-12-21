#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr/asset_serializer/serializers/opaque_material_asset_persistence.hpp>
#include <omega_pbr/asset_serializer/serializers/pbr_opaque_material_asset_persistence.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_pbr/material/materials/pbr_opaque_material.hpp>
#include <omega_pbr/renderable/pbr_opaque_renderable.hpp>
#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega_pbr/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>

namespace omega
{

void register_pbr_surface_component_serializers(ComponentSerializationRegistry& registry)
{
    register_pbr_opaque_renderable_serializer(registry);
}

void register_pbr_surface_runtime(ComponentSerializationRegistry& component_serializers,
                                  AssetSerializationRegistry& asset_serializers, GraphicsSystem& graphics)
{
    register_pbr_surface_component_serializers(component_serializers);
    auto& assets = graphics.assets();
    asset_serializers.register_serializer<MaterialHandle<OpaqueMaterial>>(
        "opaque_material", make_opaque_material_asset_persistence(assets));
    asset_serializers.register_serializer<MaterialHandle<PbrOpaqueMaterial>>(
        "pbr_opaque_material", make_pbr_opaque_material_asset_persistence(assets));

    graphics.asset_usage().register_component<PbrOpaqueRenderable>(
        [](const auto& renderable, auto&& visit)
        {
            visit(renderable.mesh);
            visit(renderable.material);
        });
}

} // namespace omega
