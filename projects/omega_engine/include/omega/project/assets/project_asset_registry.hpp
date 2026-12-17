#ifndef OMEGA_PROJECT_ASSET_REGISTRY_HPP
#define OMEGA_PROJECT_ASSET_REGISTRY_HPP

#include <omega/graphics/assets/core/asset_id.hpp>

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

using PersistentAssetId = std::string;

// The registered relationship between a durable key and a runtime handle
struct PersistentAssetType
{
    std::string key;
    std::type_index handle_type = typeid(void);
};

struct ProjectAssetDesc
{
    PersistentAssetId id;
    std::string type;
    std::string name;
    std::string source_key;
    nlohmann::json data = nlohmann::json::object();
    bool pending = false; // Session-only identity, not yet published to disk
};

// The registry records project identity separately from session handles
class ProjectAssetRegistry
{
  public:
    void load(const std::filesystem::path& directory);
    void save() const;

    const std::filesystem::path& directory() const;
    const std::map<PersistentAssetId, ProjectAssetDesc>& entries() const;
    const ProjectAssetDesc* find(const PersistentAssetId& id) const;
    const ProjectAssetDesc* find_source(std::string_view key) const;

    void put(ProjectAssetDesc desc);
    void bind(const PersistentAssetId& id, AssetId handle, const PersistentAssetType& type, uint64_t revision = 0);
    const PersistentAssetId* find_id(AssetId handle) const;
    std::optional<AssetId> find_handle(const PersistentAssetId& id) const;
    uint64_t revision(const PersistentAssetId& id) const;

    template <typename T> T resolve(const PersistentAssetId& id) const;
    template <typename T> PersistentAssetId identify(T handle) const;

    // Blob names are UUID-derived, never arbitrary serialized paths
    std::filesystem::path blob_path(const PersistentAssetId& blob_id) const;

  private:
    struct Binding
    {
        AssetId handle;
        uint64_t revision;
    };

    std::filesystem::path m_directory;
    std::map<PersistentAssetId, ProjectAssetDesc> m_entries;
    std::map<PersistentAssetId, Binding> m_bindings;
    std::unordered_map<AssetId, PersistentAssetId, AssetIdHash> m_ids;
};

template <typename T> T ProjectAssetRegistry::resolve(const PersistentAssetId& id) const
{
    const auto handle = find_handle(id);
    if (!handle || handle->type != typeid(T))
        throw std::invalid_argument("Unresolved or incompatible project asset: " + id);

    return {handle->index, handle->generation};
}

template <typename T> PersistentAssetId ProjectAssetRegistry::identify(T handle) const
{
    const auto* id = find_id(AssetId::from(handle));
    if (!id)
        throw std::invalid_argument("Asset has no persistent project identity");

    return *id;
}

} // namespace omega

#endif // OMEGA_PROJECT_ASSET_REGISTRY_HPP
