#include <omega_editor/selection/handlers/material_selection_handler.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>
#include <omega_editor/inspectors/material_inspector.hpp>
#include <omega_editor/panels/material_assets_panel.hpp>
#include <omega_editor/selection/handlers/graphics_asset_name.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

namespace omega_editor
{

void register_material_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                         const MaterialEditorRegistry& editors, MaterialInspector& inspector,
                                         MaterialAssetsPanel& panel, AssetSelectionNavigation navigation)
{
    // Register the handle types exposed by the material editor registry
    for (const auto& editor : editors.editors())
        registry.register_handler(editor.type, {.is_valid =
                                                    [&editors, &assets](omega::AssetId id)
                                                {
                                                    const auto* material_editor = editors.find(id);
                                                    return material_editor && material_editor->has(id, assets);
                                                },
                                                .display_name = [&assets](omega::AssetId id)
                                                { return graphics_asset_name(assets, id, "Material"); },
                                                .inspect = [&inspector](omega::AssetId id) { inspector.render(id); },
                                                .navigate =
                                                    [&panel, navigation](omega::AssetId id)
                                                {
                                                    return navigation.select(panel, id);
                                                }});
}

} // namespace omega_editor
