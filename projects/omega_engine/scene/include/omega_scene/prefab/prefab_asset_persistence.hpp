#ifndef OMEGA_PREFAB_ASSET_PERSISTENCE_HPP
#define OMEGA_PREFAB_ASSET_PERSISTENCE_HPP

namespace omega
{

class AssetSerializationRegistry;
class PrefabSystem;

void register_prefab_asset_serializer(AssetSerializationRegistry& registry, PrefabSystem& prefabs);

} // namespace omega

#endif // OMEGA_PREFAB_ASSET_PERSISTENCE_HPP
