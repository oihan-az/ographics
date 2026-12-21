#include <omega_editor/selection/handlers/mesh_selection_handler.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>
#include <omega_editor/inspectors/mesh_inspector.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>
#include <omega_editor/selection/handlers/graphics_asset_name.hpp>

namespace omega_editor
{

void register_mesh_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                     MeshInspector& inspector, AssetBrowserPanel& panel,
                                     AssetSelectionNavigation navigation)
{
    registry.register_handler<omega::MeshHandle>(
        {.is_valid = [&assets](omega::MeshHandle handle) { return assets.inspect(handle) != nullptr; },
         .display_name = [&assets](omega::MeshHandle handle)
         { return graphics_asset_name(assets, omega::ErasedHandle::from(handle), "Mesh"); },
         .inspect = [&inspector](omega::MeshHandle handle) { inspector.render(handle); },
         .navigate =
             [&panel, navigation](omega::MeshHandle handle)
         {
             return navigation.select(panel, handle);
         }});
}

} // namespace omega_editor
