#include <omega_editor/asset_authoring/register_asset_authoring.hpp>
#include <omega_editor/asset_authoring/authorers/opaque_material_authoring.hpp>
#include <omega_editor/asset_authoring/authorers/pbr_opaque_material_authoring.hpp>
#include <omega_editor/asset_authoring/authorers/prefab_authoring.hpp>

namespace omega_editor
{

void register_asset_authoring(AssetAuthoringRegistry& registry, omega::GraphicsAssetSystem& assets,
                              omega::PrefabSystem& prefabs)
{
    register_opaque_material_authoring(registry, assets);
    register_pbr_opaque_material_authoring(registry, assets);
    register_prefab_authoring(registry, prefabs);
}

} // namespace omega_editor
