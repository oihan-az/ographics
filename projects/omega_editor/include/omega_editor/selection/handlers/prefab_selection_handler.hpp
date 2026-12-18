#ifndef OMEGA_EDITOR_PREFAB_SELECTION_HANDLER_HPP
#define OMEGA_EDITOR_PREFAB_SELECTION_HANDLER_HPP

namespace omega
{

class PrefabSystem;

} // namespace omega

namespace omega_editor
{

class AssetSelectionRegistry;
struct AssetSelectionNavigation;
class PrefabInspector;
class PrefabAssetsPanel;

void register_prefab_selection_handler(AssetSelectionRegistry& registry, const omega::PrefabSystem& prefabs,
                                       PrefabInspector& inspector, PrefabAssetsPanel& panel,
                                       AssetSelectionNavigation navigation);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_SELECTION_HANDLER_HPP
