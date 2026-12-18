#ifndef OMEGA_PREFAB_SYSTEM_HPP
#define OMEGA_PREFAB_SYSTEM_HPP

#include <omega/prefab/prefab_asset.hpp>
#include <omega/prefab/prefab_handle.hpp>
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
    EntityHierarchyInstance instantiate(PrefabHandle handle, Entity parent = {});

    const PrefabAsset* get(PrefabHandle handle) const;
    bool is_valid(PrefabHandle handle) const { return get(handle) != nullptr; }
    bool rename(PrefabHandle handle, std::string name);
    bool retain(PrefabHandle handle);
    bool release(PrefabHandle handle);
    bool destroy(PrefabHandle handle);

    // Release instance holds only after deferred ECS and asset-usage updates have completed
    void update();

    template <typename F> void for_each(F&& callback) const
    {
        for (size_t i = 0; i < m_slots.size(); ++i)
            if (const auto& slot = m_slots[i]; slot.asset)
                callback(PrefabHandle{static_cast<uint32_t>(i), slot.generation}, *slot.asset);
    }

  private:
    struct Slot
    {
        uint32_t generation = 0;
        uint32_t owners = 0;
        std::optional<PrefabAsset> asset;
    };

    Slot* find(PrefabHandle handle);
    const Slot* find(PrefabHandle handle) const;
    void release_dependencies(const PrefabAsset& asset);

    EntitySystem& m_entities;
    ComponentSystem& m_components;
    HierarchySystem& m_hierarchy;
    const ComponentSerializationRegistry& m_component_serializers;
    const AssetSerializationRegistry& m_assets;

    std::vector<Slot> m_slots;
    std::vector<uint32_t> m_free;
    std::vector<PrefabHandle> m_pending_instances;
};

} // namespace omega

#endif // OMEGA_PREFAB_SYSTEM_HPP
