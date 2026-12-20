#ifndef OMEGA_PERSISTENT_ASSET_REGISTRY_HPP
#define OMEGA_PERSISTENT_ASSET_REGISTRY_HPP

#include <omega_serialization/asset/asset_reference.hpp>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typeindex>
#include <unordered_map>

namespace omega
{

// The registered relationship between a durable key and a runtime handle
struct PersistentAssetType
{
    std::string key;
    std::type_index handle_type = typeid(void);
};

struct PersistentAssetDesc
{
    PersistentAssetId id;
    std::string type;
    std::string name;
    std::string source_key;
    nlohmann::json data = nlohmann::json::object();
    bool pending = false; // Session-only identity, not yet published to disk
};

// The registry records persistent identity separately from session handles
class PersistentAssetRegistry
{
  public:
    void load(const std::filesystem::path& directory);
    void save() const;

    const std::filesystem::path& directory() const;
    const std::map<PersistentAssetId, PersistentAssetDesc>& entries() const;
    const PersistentAssetDesc* find(const PersistentAssetId& id) const;
    const PersistentAssetDesc* find_source(std::string_view key) const;

    void put(PersistentAssetDesc desc);
    void erase(const PersistentAssetId& id);
    void bind(const PersistentAssetId& id, ErasedHandle handle, const PersistentAssetType& type, uint64_t revision = 0);
    const PersistentAssetId* find_id(ErasedHandle handle) const;
    std::optional<ErasedHandle> find_handle(const PersistentAssetId& id) const;
    uint64_t revision(const PersistentAssetId& id) const;

    // Reference callbacks are valid while this registry is alive
    AssetReferenceWriter reference_writer() const;
    AssetReferenceReader reference_reader() const;

    template <typename T> T resolve(const PersistentAssetId& id) const;
    template <typename T> PersistentAssetId identify(T handle) const;

    // Blob names are UUID-derived, never arbitrary serialized paths
    std::filesystem::path blob_path(const PersistentAssetId& blob_id) const;

  private:
    struct Binding
    {
        ErasedHandle handle;
        uint64_t revision;
    };

    std::filesystem::path m_directory;
    std::map<PersistentAssetId, PersistentAssetDesc> m_entries;
    std::map<PersistentAssetId, Binding> m_bindings;
    std::unordered_map<ErasedHandle, PersistentAssetId, ErasedHandleHash> m_ids;
};

template <typename T> T PersistentAssetRegistry::resolve(const PersistentAssetId& id) const
{
    const auto handle = find_handle(id);
    if (!handle || handle->type != typeid(T))
        throw std::invalid_argument("Unresolved or incompatible persistent asset: " + id);

    return {handle->index, handle->generation};
}

template <typename T> PersistentAssetId PersistentAssetRegistry::identify(T handle) const
{
    const auto* id = find_id(ErasedHandle::from(handle));
    if (!id)
        throw std::invalid_argument("Asset has no persistent identity");

    return *id;
}

} // namespace omega

#endif // OMEGA_PERSISTENT_ASSET_REGISTRY_HPP
