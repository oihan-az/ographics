#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>

#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace omega
{

PrefabSystem::PrefabSystem(EntitySystem& entities, ComponentSystem& components, HierarchySystem& hierarchy,
                           const ComponentSerializationRegistry& component_serializers,
                           const AssetSerializationRegistry& assets)
    : m_entities(entities),
      m_components(components),
      m_hierarchy(hierarchy),
      m_component_serializers(component_serializers),
      m_assets(assets)
{
}

PrefabSystem::~PrefabSystem()
{
    update();
    m_prefabs.for_each([this](const Record& record) { release_dependencies(record.asset); });
}

const PrefabAsset* PrefabSystem::get(PrefabHandle handle) const
{
    const auto* record = m_prefabs.get(handle);
    return record ? &record->asset : nullptr;
}

PrefabHandle PrefabSystem::create(PrefabAsset asset)
{
    EntityHierarchySerializer::validate(asset.hierarchy);
    size_t roots = 0;
    for (const auto& entity : asset.hierarchy.entities)
        if (!entity.parent)
            ++roots;

    if (roots != 1 || asset.name.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("A prefab requires a name and exactly one root");

    std::vector<ErasedHandle> retained;
    retained.reserve(asset.references.size());
    try
    {
        for (const auto& [id, handle] : asset.references)
        {
            if (!is_canonical_uuid(id) || id == nil_uuid)
                throw std::invalid_argument("Invalid prefab asset reference ID");

            const auto& serializer = m_assets.require(handle.type);
            if (!serializer.inspect(handle) || !serializer.retain(handle))
                throw std::invalid_argument("Unavailable prefab dependency: " + id);

            retained.push_back(handle);
        }

        return m_prefabs.insert(std::make_unique<Record>(std::move(asset)));
    }
    catch (...)
    {
        for (auto handle : retained)
            m_assets.require(handle.type).release(handle);
        throw;
    }
}

PrefabHandle PrefabSystem::capture(Entity root, std::string name)
{
    EntityHierarchyEntities members;
    std::vector<Entity> pending{root};
    while (!pending.empty())
    {
        const auto entity = pending.back();
        pending.pop_back();
        if (!m_entities.is_alive(entity) || !members.emplace(entity, generate_uuid()).second)
            throw std::invalid_argument("Invalid prefab subtree");

        for (auto child : m_hierarchy.get_children(entity))
            pending.push_back(child);
    }

    PrefabAsset asset{.name = std::move(name)};
    std::unordered_map<ErasedHandle, PersistentAssetId, ErasedHandleHash> ids;
    ComponentSerializationContext context;
    context.write_asset = [&](ErasedHandle handle) -> PersistentAssetId
    {
        if (const auto it = ids.find(handle); it != ids.end())
            return it->second;

        auto id = generate_uuid();
        if (!asset.references.emplace(id, handle).second)
            throw std::runtime_error("Prefab reference UUID collision");

        ids.emplace(handle, id);
        return id;
    };

    asset.hierarchy = EntityHierarchySerializer::capture(members, m_entities, m_components, m_hierarchy,
                                                         m_component_serializers, context, true);
    return create(std::move(asset));
}

EntityHierarchyInstance PrefabSystem::instantiate(PrefabHandle handle, Entity parent)
{
    const auto* asset = get(handle);
    if (!asset)
        throw std::invalid_argument("Invalid prefab handle");

    ComponentSerializationContext context;
    context.read_asset = [asset](const PersistentAssetId& id)
    {
        const auto it = asset->references.find(id);
        if (it == asset->references.end())
            throw std::invalid_argument("Unresolved prefab asset reference: " + id);

        return it->second;
    };

    // Retain the prefab until deferred components have acquired their asset references
    m_pending_instances.push_back(handle);
    if (!retain(handle))
    {
        m_pending_instances.pop_back();
        throw std::runtime_error("Could not retain prefab for instantiation");
    }

    try
    {
        return EntityHierarchySerializer::instantiate(asset->hierarchy, m_entities, m_components, m_hierarchy,
                                                      m_component_serializers, context, parent);
    }
    catch (...)
    {
        m_pending_instances.pop_back();
        release(handle);
        throw;
    }
}

bool PrefabSystem::rename(PrefabHandle handle, std::string name)
{
    auto* record = m_prefabs.get(handle);
    if (!record || name.find_first_not_of(" \t\r\n") == std::string::npos)
        return false;

    record->asset.name = std::move(name);
    return true;
}

bool PrefabSystem::retain(PrefabHandle handle)
{
    auto* record = m_prefabs.get(handle);
    if (!record || record->owners == std::numeric_limits<uint32_t>::max())
        return false;

    ++record->owners;
    return true;
}

bool PrefabSystem::release(PrefabHandle handle)
{
    auto* record = m_prefabs.get(handle);
    if (!record || !record->owners)
        return false;

    --record->owners;
    return true;
}

void PrefabSystem::release_dependencies(const PrefabAsset& asset)
{
    for (const auto& [id, handle] : asset.references)
        m_assets.require(handle.type).release(handle);
}

void PrefabSystem::set_listed(PrefabHandle handle, bool listed)
{
    if (auto* record = m_prefabs.get(handle))
        record->listed = listed;
}

bool PrefabSystem::destroy(PrefabHandle handle)
{
    auto* record = m_prefabs.get(handle);
    if (!record || record->owners)
        return false;

    auto removed = m_prefabs.extract(handle);
    release_dependencies(removed->asset);
    return true;
}

void PrefabSystem::update()
{
    for (auto handle : m_pending_instances)
        release(handle);

    m_pending_instances.clear();
}

} // namespace omega
