#ifndef OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_HPP
#define OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_HPP

#include <omega/project/assets/project_asset_system.hpp>

#include <functional>
#include <map>
#include <string>
#include <typeindex>
#include <vector>

namespace omega_editor
{

class AssetAuthoringRegistry;

// One authoring operation owns its newly created runtime assets until they have
// all been registered with the project. Adapters must create through this context
class AssetAuthoringContext
{
  public:
    std::string unique_name(std::string base) const;

    template <typename THandle, typename TFactory> THandle create(std::string base_name, TFactory&& factory);

  private:
    friend class AssetAuthoringRegistry;

    AssetAuthoringContext(omega::ProjectAssetSystem& project, const omega::AssetSerializationRegistry& serializers);
    ~AssetAuthoringContext();
    AssetAuthoringContext(const AssetAuthoringContext&) = delete;
    AssetAuthoringContext& operator=(const AssetAuthoringContext&) = delete;

    std::vector<omega::ErasedHandle> commit(omega::ErasedHandle root);

    omega::ProjectAssetSystem& m_project;
    const omega::AssetSerializationRegistry& m_serializers;
    std::vector<omega::ErasedHandle> m_created;
};

template <typename THandle> struct AssetAuthoring
{
    std::function<THandle(AssetAuthoringContext&)> create;
    std::function<THandle(AssetAuthoringContext&, THandle, std::string)> duplicate;
};

struct AssetAuthoringEntry : AssetAuthoring<omega::ErasedHandle>
{
    std::string name;
};

class AssetAuthoringRegistry
{
  public:
    AssetAuthoringRegistry(omega::ProjectAssetSystem& project, const omega::AssetSerializationRegistry& serializers);

    template <typename THandle> void register_type(std::string name, AssetAuthoring<THandle> authoring);

    template <typename THandle, typename TFactory> THandle author(std::string base_name, TFactory&& factory);

    const std::map<std::type_index, AssetAuthoringEntry>& entries() const;
    bool is_open() const;
    bool can_edit(omega::ErasedHandle source) const;
    bool can_duplicate(omega::ErasedHandle source) const;

    using RecordLifecycle = std::function<void(std::string, std::span<const omega::ErasedHandle>, bool)>;
    void set_lifecycle_history(RecordLifecycle record);
    void set_scene_asset_use_check(omega::ProjectAssetSystem::CheckSceneUse check);
    const omega::ProjectAssetSystem::CheckSceneUse& scene_asset_use_check() const;
    std::string delete_block_reason(omega::ErasedHandle source) const;
    void erase(omega::ErasedHandle source);
    void set_rename_history(std::function<void(std::function<bool(bool)>)> record);
    void rename(omega::ErasedHandle source, std::string name);
    omega::ErasedHandle create(std::type_index type);
    omega::ErasedHandle duplicate(omega::ErasedHandle source);

  private:
    omega::ProjectAssetSystem& m_project;
    const omega::AssetSerializationRegistry& m_serializers;
    std::function<void(std::function<bool(bool)>)> m_record_rename;
    RecordLifecycle m_record_lifecycle;
    omega::ProjectAssetSystem::CheckSceneUse m_check_scene_use;
    std::map<std::type_index, AssetAuthoringEntry> m_entries;
};

} // namespace omega_editor

#include <omega_editor/asset_authoring/asset_authoring_registry.tpp>

#endif // OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_HPP
