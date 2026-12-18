#ifndef OMEGA_EDITOR_MATERIAL_SELECTION_HANDLER_HPP
#define OMEGA_EDITOR_MATERIAL_SELECTION_HANDLER_HPP

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class AssetSelectionRegistry;
struct AssetSelectionNavigation;
class MaterialInspector;
class MaterialAssetsPanel;
class MaterialEditorRegistry;

void register_material_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                         const MaterialEditorRegistry& editors, MaterialInspector& inspector,
                                         MaterialAssetsPanel& panel, AssetSelectionNavigation navigation);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MATERIAL_SELECTION_HANDLER_HPP
