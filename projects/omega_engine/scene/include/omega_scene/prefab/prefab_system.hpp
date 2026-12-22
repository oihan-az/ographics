#ifndef OMEGA_PREFAB_SYSTEM_HPP
#define OMEGA_PREFAB_SYSTEM_HPP

#include <omega_scene/prefab/prefab_asset.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>
#include <omega_assets/asset_pool.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega_serialization/asset/asset_serialization_registry.hpp>

namespace omega
{

class PrefabSystem
{
  public:
    PrefabSystem(EntitySystem& entities, ComponentSystem& components, HierarchySystem& hierarchy,
                 const ComponentSerializationRegistry& component_serializers, const AssetSerializationRegistry& assets);
    ~PrefabSystem();
    PrefabSystem(const PrefabSystem&) = delete;
    PrefabSystem& operator=(const PrefabSystem&) = delete;

    PrefabHandle create(PrefabAsset asset);
    PrefabHandle capture(Entity root, std::string name);
    EntityHierarchyInstance instantiate(PrefabHandle handle, Entity parent = {}, bool linked = false);
    bool set_properties(PrefabHandle handle, const EntityHierarchyDesc& expected, EntityHierarchyDesc edited);
    bool set_content(PrefabHandle handle, const PrefabAsset& expected, PrefabAsset edited);
    void synchronize_connections();

    const PrefabAsset* get(PrefabHandle handle) const;
    bool is_valid(PrefabHandle handle) const { return get(handle) != nullptr; }
    bool rename(PrefabHandle handle, std::string name);
    bool retain(PrefabHandle handle);
    bool release(PrefabHandle handle);
    bool destroy(PrefabHandle handle);
    void set_listed(PrefabHandle handle, bool listed);

    // Release instance holds only after deferred ECS and asset-usage updates have completed
    void update();

    template <typename TF> void for_each(TF&& callback) const
    {
        m_prefabs.for_each_with_handle(
            [&callback](PrefabHandle handle, const Record& record)
            {
                if (record.listed)
                    callback(handle, record.asset);
            });
    }

  private:
    struct Record
    {
        PrefabAsset asset;
        uint32_t owners = 0;
        bool listed = true;
    };

    void release_dependencies(const PrefabAsset& asset);

    EntitySystem& m_entities;
    ComponentSystem& m_components;
    HierarchySystem& m_hierarchy;
    const ComponentSerializationRegistry& m_component_serializers;
    const AssetSerializationRegistry& m_assets;

    AssetPool<PrefabHandle, Record> m_prefabs;
    std::vector<PrefabHandle> m_pending_instances;
};

} // namespace omega

#endif // OMEGA_PREFAB_SYSTEM_HPP
