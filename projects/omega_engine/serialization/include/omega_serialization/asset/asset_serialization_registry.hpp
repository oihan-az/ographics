#ifndef OMEGA_ASSET_SERIALIZATION_REGISTRY_HPP
#define OMEGA_ASSET_SERIALIZATION_REGISTRY_HPP

#include <omega_serialization/asset/asset_serialization_context.hpp>
#include <omega_serialization/asset/persistent_asset_registry.hpp>

#include <functional>
#include <map>
#include <optional>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace omega
{

struct AssetRuntimeState
{
    std::string name;
    uint64_t revision = 0;
    nlohmann::json metadata = nlohmann::json::object();
};

// Concrete implementations work with their own handle type
template <typename THandle> struct AssetSerializer
{
    bool allow_unloaded = false;

    std::function<std::optional<AssetRuntimeState>(THandle)> inspect;
    // Replay may restore an empty stored name
    std::function<bool(THandle, std::string)> rename;
    std::function<bool(THandle)> retain;
    std::function<void(THandle)> release;
    std::function<void(THandle, bool)> set_listed;

    // Return only references expressed by this format, not arbitrary JSON strings
    std::function<std::vector<PersistentAssetId>(const nlohmann::json&)> dependencies;
    std::function<nlohmann::json(THandle, const PersistentAssetDesc*, bool, const AssetSerializationContext&)> capture;
    std::function<THandle(const PersistentAssetDesc&, const PersistentAssetRegistry&)> restore;

    // Defer runtime settings until the complete graph is restored
    std::function<void(THandle, const PersistentAssetDesc&)> finalize;
    // Cleanup callbacks must not throw, including when retain or finalize failed
    std::function<void(THandle)> reset;
    std::function<void(THandle)> destroy;
};

// Erasure exists only at the boundary with persistence orchestration
struct AssetSerializationEntry : AssetSerializer<ErasedHandle>, PersistentAssetType
{
};

class AssetSerializationRegistry
{
  public:
    template <typename THandle> void register_serializer(std::string key, AssetSerializer<THandle> serializer);

    const AssetSerializationEntry& require(std::type_index type) const;
    const AssetSerializationEntry& require(std::string_view key) const;

    std::vector<std::string> registered_keys() const
    {
        std::vector<std::string> keys;
        keys.reserve(m_entries.size());
        for (const auto& [key, entry] : m_entries)
            keys.push_back(key);
        return keys;
    }

  private:
    template <typename THandle> static THandle as_handle(ErasedHandle id);
    void add(AssetSerializationEntry entry);
    std::map<std::string, AssetSerializationEntry, std::less<>> m_entries;
    std::unordered_map<std::type_index, std::string> m_types;
};

} // namespace omega

#include <omega_serialization/asset/asset_serialization_registry.tpp>

#endif // OMEGA_ASSET_SERIALIZATION_REGISTRY_HPP
