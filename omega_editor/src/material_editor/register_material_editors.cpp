#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_editor/material_editor/register_material_editors.hpp>

#include <omega_editor/material_editor/editors/opaque_material_editor.hpp>
#include <omega_editor/material_editor/editors/pbr_opaque_material_editor.hpp>

#include <omega/material/materials/opaque_material.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

namespace
{

ImVec4 opaque_preview_color(const omega::OpaqueMaterial& material)
{
    const auto& color = material.base_color_factor;

    return ImVec4(color.x, color.y, color.z, 1.0f);
}

} // namespace

namespace omega_editor
{

void register_material_editors(MaterialEditorRegistry& registry)
{
    registry.register_material<omega::OpaqueMaterial>(
        "Opaque", edit_opaque_material,
        [](const omega::OpaqueMaterial& material, const omega::GraphicsAssetSystem&) -> std::optional<MaterialPreview>
        {
            return MaterialPreview
            {
                .color = opaque_preview_color(material),
                .texture = material.base_color_texture
            };
        });

    registry.register_material<omega::PbrOpaqueMaterial>(
        "PBR Opaque", edit_pbr_opaque_material,
        [](const omega::PbrOpaqueMaterial& material, const omega::GraphicsAssetSystem& materials) -> std::optional<MaterialPreview>
        {
            const auto* opaque = materials.get(material.opaque_material);
            if (!opaque)
                return std::nullopt;

            return MaterialPreview
            {
                .color = opaque_preview_color(*opaque)
            };
        });
}

} // namespace omega_editor