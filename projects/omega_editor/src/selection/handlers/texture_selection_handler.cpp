#include <omega_editor/selection/handlers/texture_selection_handler.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>
#include <omega_editor/inspectors/texture_inspector.hpp>
#include <omega_editor/panels/texture_assets_panel.hpp>
#include <omega_editor/selection/handlers/graphics_asset_name.hpp>

namespace omega_editor
{

void register_texture_selection_handler(AssetSelectionRegistry& registry, const omega::GraphicsAssetSystem& assets,
                                        TextureInspector& inspector, TextureAssetsPanel& panel,
                                        AssetSelectionNavigation navigation)
{
    registry.register_handler<omega::TextureHandle>(
        {.is_valid = [&assets](omega::TextureHandle handle) { return assets.inspect(handle) != nullptr; },
         .display_name = [&assets](omega::TextureHandle handle)
         { return graphics_asset_name(assets, omega::ErasedHandle::from(handle), "Texture"); },
         .inspect = [&inspector](omega::TextureHandle handle) { inspector.render(handle); },
         .navigate =
             [&panel, navigation](omega::TextureHandle handle)
         {
             return navigation.select(panel, handle);
         }});
}

} // namespace omega_editor
