#ifndef OMEGA_PROJECT_ASSET_SYSTEM_HPP
#define OMEGA_PROJECT_ASSET_SYSTEM_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <span>
#include <unordered_set>

namespace omega
{

// One project per engine session. Owns external references through registered adapters
class ProjectAssetSystem
{
  public:
    explicit ProjectAssetSystem(const AssetSerializationRegistry& serializers);
    ~ProjectAssetSystem();

    ProjectAssetSystem(const ProjectAssetSystem&) = delete;
    ProjectAssetSystem& operator=(const ProjectAssetSystem&) = delete;

    void open(const std::filesystem::path& directory);
    bool is_open() const;
    const PersistentAssetRegistry& registry() const;

    PersistentAssetId persist(ErasedHandle handle, std::string source_key = {});
    // The optional source key identifies the first asset in the batch
    void persist(std::span<const ErasedHandle> handles, std::string source_key = {});

    void register_assets(std::span<const ErasedHandle> handles);
    void rename(ErasedHandle handle, std::string name);
    bool is_pending(ErasedHandle handle) const;
    bool is_detached(ErasedHandle handle) const;

    using AssetIds = std::vector<PersistentAssetId>;
    using CheckSceneUse = std::function<void(std::span<const PersistentAssetId>)>;
    using SetMembership = std::function<bool(bool listed)>;
    SetMembership membership_edit(AssetIds ids, CheckSceneUse check_scene_use);
    void require_removable(std::span<const PersistentAssetId> ids, const CheckSceneUse& check_scene_use) const;

    void save();
    bool has_changes() const;

  private:
    using AssetDependencies = std::unordered_map<PersistentAssetId, AssetIds>;
    AssetDependencies checked_detach_dependencies(std::span<const PersistentAssetId> ids,
                                                  const CheckSceneUse& check_scene_use) const;
    void collect_detached_assets();
    void persist_assets(std::span<const ErasedHandle> handles, const std::string& source_key);

    const AssetSerializationRegistry& m_serializers;
    PersistentAssetRegistry m_registry;
    std::unordered_set<PersistentAssetId> m_saved_ids;
    // True once the last history record holding the removed asset releases it
    std::unordered_map<ErasedHandle, bool, ErasedHandleHash> m_detached;
};

} // namespace omega

#endif // OMEGA_PROJECT_ASSET_SYSTEM_HPP
