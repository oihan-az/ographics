#ifndef OMEGA_EDITOR_MESH_SELECTION_HANDLER_HPP
#define OMEGA_EDITOR_MESH_SELECTION_HANDLER_HPP

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

class AssetSelectionRegistry;
struct AssetSelectionNavigation;
class MeshInspector;
class AssetBrowserPanel;

void register_mesh_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                     MeshInspector& inspector, AssetBrowserPanel& panel,
                                     AssetSelectionNavigation navigation);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_SELECTION_HANDLER_HPP
