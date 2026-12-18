#ifndef OMEGA_EDITOR_ASSET_INSPECTOR_HPP
#define OMEGA_EDITOR_ASSET_INSPECTOR_HPP

namespace omega_editor
{

class InspectorRegistry;
class AssetSelectionRegistry;

void register_asset_inspector(InspectorRegistry& registry, const AssetSelectionRegistry& assets);

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_INSPECTOR_HPP
