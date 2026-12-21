#include <omega_editor/selection/handlers/prefab_selection_handler.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>
#include <omega_editor/inspectors/prefab_inspector.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>
#include <omega_scene/prefab/prefab_system.hpp>

#include <string>

namespace omega_editor
{

void register_prefab_selection_handler(AssetSelectionRegistry& registry, const omega::PrefabSystem& prefabs,
                                       PrefabInspector& inspector, AssetBrowserPanel& panel,
                                       AssetSelectionNavigation navigation)
{
    registry.register_handler<omega::PrefabHandle>(
        {.is_valid = [&prefabs](omega::PrefabHandle handle) { return prefabs.is_valid(handle); },
         .display_name =
             [&prefabs](omega::PrefabHandle handle)
         {
             const auto* prefab = prefabs.get(handle);
             return prefab && !prefab->name.empty() ? prefab->name : "Prefab " + std::to_string(handle.index);
         },
         .inspect = [&inspector](omega::PrefabHandle handle) { inspector.render(handle); },
         .navigate =
             [&panel, navigation](omega::PrefabHandle handle)
         {
             return navigation.select(panel, handle);
         }});
}

} // namespace omega_editor
