#include <omega_opaque_material_editor/model/materials/opaque_model_material.hpp>
#include <omega_importing/model/model_import_context.hpp>

namespace omega::importing
{

MaterialHandle<OpaqueMaterial> import_opaque_material(const ImportedOpaqueMaterial& source, ModelImportContext& context)
{
    OpaqueMaterial material{};
    material.base_color_factor = source.base_color_factor;
    material.base_color_texture = context.resolve_texture(source.base_color_texture);
    material.alpha_mask = source.alpha_mask;
    material.alpha_cutoff = source.alpha_cutoff;
    return context.create([&](GraphicsAssetSystem& assets) { return assets.create(material); });
}

} // namespace omega::importing
