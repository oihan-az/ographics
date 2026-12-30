#include <omega_pbr_surface_editor/model/materials/pbr_opaque_model_material.hpp>

#include <omega_pbr_surface_editor/model/materials/imported_pbr_opaque_material.hpp>
#include <omega_opaque_material_editor/model/materials/opaque_model_material.hpp>
#include <omega_importing/model/model_material_import_registry.hpp>
#include <omega_importing/model/model_primitive_registry.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_importing/prefab_import_builder.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>

namespace omega::importing
{

void register_pbr_opaque_model_material(ModelMaterialImportRegistry& importers)
{
    importers.register_importer<ImportedPbrOpaqueMaterial, MaterialHandle<PbrOpaqueMaterial>>(
        [](const ImportedPbrOpaqueMaterial& source, ModelImportContext& context)
        {
            PbrOpaqueMaterial material{};
            material.opaque_material = import_opaque_material(source.opaque_material, context);
            material.metallic_factor = source.metallic_factor;
            material.roughness_factor = source.roughness_factor;
            material.emissive_factor = source.emissive_factor;
            material.normal_scale = source.normal_scale;
            material.double_sided = source.double_sided;
            material.occlusion_strength = source.occlusion_strength;
            material.metallic_roughness_texture = context.resolve_texture(source.metallic_roughness_texture);
            material.normal_texture = context.resolve_texture(source.normal_texture);
            material.occlusion_texture = context.resolve_texture(source.occlusion_texture);
            material.emissive_texture = context.resolve_texture(source.emissive_texture);

            return context.create([&](GraphicsAssetSystem& assets) { return assets.create(material); });
        });
}

void register_pbr_opaque_model_primitive(ModelPrimitiveRegistry& primitives)
{
    primitives.register_handler<MaterialHandle<PbrOpaqueMaterial>>(
        [](PrefabImportBuilder& builder, size_t entity, MeshHandle mesh, MaterialHandle<PbrOpaqueMaterial> material)
        {
            PbrOpaqueRenderable renderable{};
            renderable.mesh = mesh;
            renderable.material = material;
            builder.add_component(entity, renderable);
            if (builder.casts_shadows())
                builder.add_component(entity, ShadowCaster{});
        });
}

} // namespace omega::importing
