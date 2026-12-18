#ifndef OMEGA_PROJECT_ASSET_SYSTEM_HPP
#define OMEGA_PROJECT_ASSET_SYSTEM_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <span>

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

    void save();
    bool has_changes() const;

  private:
    void persist_assets(std::span<const ErasedHandle> handles, const std::string& source_key);

    const AssetSerializationRegistry& m_serializers;
    PersistentAssetRegistry m_registry;
};

} // namespace omega

#endif // OMEGA_PROJECT_ASSET_SYSTEM_HPP
