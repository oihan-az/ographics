#ifndef OMEGA_PROJECT_ASSET_SYSTEM_HPP
#define OMEGA_PROJECT_ASSET_SYSTEM_HPP

#include <omega/project/assets/project_asset_registry.hpp>

#include <span>
#include <unordered_set>

namespace omega
{

class GraphicsAssetSystem;
class ModelSystem;

// One project per engine session. Owns external references to loaded project assets
class ProjectAssetSystem
{
  public:
    explicit ProjectAssetSystem(GraphicsAssetSystem& assets);
    ~ProjectAssetSystem();

    ProjectAssetSystem(const ProjectAssetSystem&) = delete;
    ProjectAssetSystem& operator=(const ProjectAssetSystem&) = delete;

    void open(const std::filesystem::path& directory, ModelSystem& models);
    bool is_open() const;
    const ProjectAssetRegistry& registry() const;

    // Persist a loaded asset and all of its dependencies in one registry transaction
    PersistentAssetId persist(AssetId handle, ModelSystem& models, std::string source_key = {});
    void persist(std::span<const AssetId> handles, ModelSystem& models);

    // Authoring operations retain session identities without writing to disk
    void register_assets(std::span<const AssetId> handles);
    void rename(AssetId handle, std::string name, ModelSystem& models);
    bool is_pending(AssetId handle) const;

    // Explicitly flush edits to previously registered assets
    void save(ModelSystem& models);
    bool has_changes() const;

  private:
    void persist_assets(std::span<const AssetId> handles, ModelSystem& models, const std::string& source_key);

    std::unordered_set<AssetId, AssetIdHash> m_renamed_models;
    GraphicsAssetSystem& m_assets;
    ProjectAssetRegistry m_registry;
};

} // namespace omega

#endif // OMEGA_PROJECT_ASSET_SYSTEM_HPP
