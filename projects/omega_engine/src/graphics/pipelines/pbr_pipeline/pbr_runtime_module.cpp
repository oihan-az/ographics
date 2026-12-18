#include <omega/graphics/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

#include <omega/asset_serializer/serializers/opaque_material_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/pbr_opaque_material_asset_persistence.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/graphics/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega/graphics/pipelines/unlit_pipeline/unlit_pipeline.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega_serialization/asset/asset_serialization_registry.hpp>

namespace omega
{

namespace
{

void register_pbr(const RuntimeRegistrationContext& context)
{
    register_pbr_component_serializers(context.component_serializers);

    auto& assets = context.graphics.assets();
    context.asset_serializers.register_serializer<MaterialHandle<OpaqueMaterial>>(
        "opaque_material", make_opaque_material_asset_persistence(assets));
    context.asset_serializers.register_serializer<MaterialHandle<PbrOpaqueMaterial>>(
        "pbr_opaque_material", make_pbr_opaque_material_asset_persistence(assets));

    context.graphics.asset_usage().register_component<PbrOpaqueRenderable>(
        [](const auto& renderable, auto&& visit)
        {
            visit(renderable.mesh);
            visit(renderable.material);
        });

    auto& pipelines = context.graphics.scene_pipelines();
    pipelines.register_pipeline<PbrPipeline>(PBR_SCENE_PIPELINE_ID, "PBR");
    pipelines.register_pipeline<UnlitPipeline>(UNLIT_SCENE_PIPELINE_ID, "Unlit");
}

} // namespace

RuntimeModule pbr_runtime_module()
{
    return {"omega.pbr", register_pbr};
}

} // namespace omega
