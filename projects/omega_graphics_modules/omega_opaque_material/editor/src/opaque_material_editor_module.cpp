#include <omega_opaque_material_editor/editor_module.hpp>
#include <omega_opaque_material/runtime.hpp>
#include <omega/engine/engine.hpp>
#include <omega_opaque_material_editor/asset_authoring/authorers/opaque_material_authoring.hpp>
#include <omega_opaque_material_editor/material_editor/editors/opaque_material_editor.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>

namespace omega_editor
{
namespace
{
void register_tools(omega::Engine& engine, const EditorRegistrationContext& context)
{
    register_opaque_material_authoring(context.authoring, engine.graphics().assets());
    context.materials.register_material<omega::OpaqueMaterial>(
        "Opaque", edit_opaque_material,
        [](const omega::OpaqueMaterial& material, const omega::GraphicsAssetSystem&) -> std::optional<MaterialPreview>
        {
            const auto& c = material.base_color_factor;
            return MaterialPreview{.color = ImVec4(c.x, c.y, c.z, 1.0f), .texture = material.base_color_texture};
        });
}
} // namespace

EditorModule opaque_material_editor_module()
{
    return {.runtime = {"omega.opaque_material", omega::register_opaque_material_runtime},
            .register_tools = register_tools,
            .display_name = "Opaque Material"};
}
} // namespace omega_editor
