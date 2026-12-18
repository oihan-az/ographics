#ifndef OMEGA_EDITOR_REGISTER_ASSET_AUTHORING_HPP
#define OMEGA_EDITOR_REGISTER_ASSET_AUTHORING_HPP

namespace omega
{
class GraphicsAssetSystem;
class PrefabSystem;
} // namespace omega

namespace omega_editor
{

class AssetAuthoringRegistry;

void register_asset_authoring(AssetAuthoringRegistry& registry, omega::GraphicsAssetSystem& assets,
                              omega::PrefabSystem& prefabs);

} // namespace omega_editor

#endif // OMEGA_EDITOR_REGISTER_ASSET_AUTHORING_HPP
