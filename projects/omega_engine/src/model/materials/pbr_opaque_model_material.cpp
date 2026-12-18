#include <omega/model/materials/pbr_opaque_model_material.hpp>

#include <omega/assets/imported_pbr_opaque_material.hpp>
#include <omega/model/model_material_import_registry.hpp>
#include <omega/model/model_primitive_registry.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/shadows/shadow_caster.hpp>

namespace omega
{

void register_pbr_opaque_model_material(ModelMaterialImportRegistry& importers, ModelPrimitiveRegistry& primitives)
{
    importers.register_importer<ImportedPbrOpaqueMaterial, MaterialHandle<PbrOpaqueMaterial>>(
        [](const ImportedPbrOpaqueMaterial& source, ModelImportContext& context)
        {
            OpaqueMaterial opaque{};
            opaque.base_color_factor = source.base_color_factor;
            opaque.base_color_texture = context.resolve_texture(source.base_color_texture);
            opaque.alpha_mask = source.alpha_mask;
            opaque.alpha_cutoff = source.alpha_cutoff;

            PbrOpaqueMaterial material{};
            material.opaque_material =
                context.create([&](GraphicsAssetSystem& assets) { return assets.create(opaque); });
            material.metallic_factor = source.metallic_factor;
            material.roughness_factor = source.roughness_factor;
            material.emissive_factor = source.emissive_factor;
            material.normal_scale = source.normal_scale;
            material.occlusion_strength = source.occlusion_strength;
            material.metallic_roughness_texture = context.resolve_texture(source.metallic_roughness_texture);
            material.normal_texture = context.resolve_texture(source.normal_texture);
            material.occlusion_texture = context.resolve_texture(source.occlusion_texture);
            material.emissive_texture = context.resolve_texture(source.emissive_texture);

            return context.create([&](GraphicsAssetSystem& assets) { return assets.create(material); });
        });

    primitives.register_handler<MaterialHandle<PbrOpaqueMaterial>>(
        [](Entity entity, MeshHandle mesh, MaterialHandle<PbrOpaqueMaterial> material, ComponentSystem& components)
        {
            PbrOpaqueRenderable renderable{};
            renderable.mesh = mesh;
            renderable.material = material;
            return components.add(entity, renderable) && components.add(entity, ShadowCaster{});
        });
}

} // namespace omega
