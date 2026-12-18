#include <omega_editor/asset_authoring/register_asset_authoring.hpp>
#include <omega_editor/asset_authoring/authorers/prefab_authoring.hpp>

namespace omega_editor
{

void register_asset_authoring(AssetAuthoringRegistry& registry, omega::PrefabSystem& prefabs)
{
    register_prefab_authoring(registry, prefabs);
}

} // namespace omega_editor
