#include <omega_scene/prefab/prefab_asset_persistence.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

namespace omega
{

void register_prefab_asset_serializer(AssetSerializationRegistry& registry, PrefabSystem& prefabs)
{
    AssetSerializer<PrefabHandle> entry;
    entry.inspect = [&prefabs](PrefabHandle handle) -> std::optional<AssetRuntimeState>
    {
        const auto* prefab = prefabs.get(handle);
        if (!prefab)
            return std::nullopt;

        return AssetRuntimeState{prefab->name};
    };
    entry.rename = [&prefabs](PrefabHandle handle, std::string name)
    {
        return prefabs.rename(handle, std::move(name));
    };
    entry.retain = [&prefabs](PrefabHandle handle)
    {
        return prefabs.retain(handle);
    };
    entry.release = [&prefabs](PrefabHandle handle)
    {
        prefabs.release(handle);
    };
    entry.set_listed = [&prefabs](PrefabHandle handle, bool listed)
    {
        prefabs.set_listed(handle, listed);
    };
    entry.dependencies = [](const nlohmann::json& data)
    {
        if (json_uint32(data.at("format_version")) != 1 || !data.at("references").is_object())
            throw std::invalid_argument("Invalid prefab format");

        std::vector<PersistentAssetId> result;
        for (const auto& [id, reference] : data.at("references").items())
            result.push_back(reference.get<PersistentAssetId>());

        return result;
    };
    entry.capture =
        [&prefabs](PrefabHandle handle, const PersistentAssetDesc*, bool, const AssetSerializationContext& context)
    {
        const auto* prefab = prefabs.get(handle);
        if (!prefab)
            throw std::invalid_argument("Invalid prefab handle");

        nlohmann::json references = nlohmann::json::object();
        for (const auto& [id, dependency] : prefab->references)
            references[id] = context.write_asset(dependency);

        return nlohmann::json{{"format_version", 1},
                              {"entities", EntityHierarchySerializer::serialize(prefab->hierarchy)},
                              {"references", std::move(references)}};
    };
    entry.restore = [&prefabs](const PersistentAssetDesc& desc, const PersistentAssetRegistry& registry)
    {
        if (json_uint32(desc.data.at("format_version")) != 1 || !desc.data.at("references").is_object())
            throw std::invalid_argument("Invalid prefab format");

        PrefabAsset asset;
        asset.name = desc.name;
        asset.hierarchy = EntityHierarchySerializer::deserialize(desc.data.at("entities"));
        for (const auto& [id, reference] : desc.data.at("references").items())
        {
            const auto binding = registry.find_handle(reference.get<PersistentAssetId>());
            if (!binding)
                throw std::invalid_argument("Unresolved prefab dependency");

            asset.references.emplace(id, *binding);
        }

        return prefabs.create(std::move(asset));
    };
    entry.finalize = [](PrefabHandle, const PersistentAssetDesc&) {};
    entry.reset = [](PrefabHandle) {};
    entry.destroy = [&prefabs](PrefabHandle handle)
    {
        prefabs.destroy(handle);
    };

    registry.register_serializer<PrefabHandle>("prefab", std::move(entry));
}

} // namespace omega
