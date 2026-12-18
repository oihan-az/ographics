#include <omega_editor/inspectors/asset_inspector.hpp>
#include <omega_editor/inspectors/inspector_registry.hpp>
#include <omega_editor/inspectors/scoped_inspector_id.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>

namespace omega_editor
{

void register_asset_inspector(InspectorRegistry& registry, const AssetSelectionRegistry& assets)
{
    registry.register_inspector<omega::ErasedHandle>(
        "AssetInspector", {.matches = {},
                           .render =
                               [&assets](const omega::ErasedHandle& asset)
                           {
                               const ScopedInspectorId scope("AssetInspector");
                               const ScopedInspectorId type(asset.type.name());
                               const ScopedInspectorId index(static_cast<int>(asset.index));
                               const ScopedInspectorId generation(static_cast<int>(asset.generation));

                               return assets.inspect(asset);
                           },
                           .reset = {}});
}

} // namespace omega_editor
