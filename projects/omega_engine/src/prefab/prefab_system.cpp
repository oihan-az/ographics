#include <omega/prefab/prefab_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>

#include <limits>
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
    for (const auto& slot : m_slots)
        if (slot.asset)
            release_dependencies(*slot.asset);
}

const PrefabSystem::Slot* PrefabSystem::find(PrefabHandle handle) const
{
    if (handle.index >= m_slots.size())
        return nullptr;

    const auto& slot = m_slots[handle.index];
    return slot.asset && slot.generation == handle.generation ? &slot : nullptr;
}

PrefabSystem::Slot* PrefabSystem::find(PrefabHandle handle)
{
    return const_cast<Slot*>(std::as_const(*this).find(handle));
}

const PrefabAsset* PrefabSystem::get(PrefabHandle handle) const
{
    const auto* slot = find(handle);
    return slot ? &*slot->asset : nullptr;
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

        uint32_t index;
        if (m_free.empty())
        {
            if (m_slots.size() >= PrefabHandle::invalid_index)
                throw std::overflow_error("Prefab storage exhausted");

            index = static_cast<uint32_t>(m_slots.size());
            m_slots.emplace_back();
        }
        else
        {
            index = m_free.back();
            m_free.pop_back();
        }

        auto& slot = m_slots[index];
        slot.asset.emplace(std::move(asset));
        return {index, slot.generation};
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
    auto* slot = find(handle);
    if (!slot || name.find_first_not_of(" \t\r\n") == std::string::npos)
        return false;

    slot->asset->name = std::move(name);
    return true;
}

bool PrefabSystem::retain(PrefabHandle handle)
{
    auto* slot = find(handle);
    if (!slot || slot->owners == std::numeric_limits<uint32_t>::max())
        return false;

    ++slot->owners;
    return true;
}

bool PrefabSystem::release(PrefabHandle handle)
{
    auto* slot = find(handle);
    if (!slot || !slot->owners)
        return false;

    --slot->owners;
    return true;
}

void PrefabSystem::release_dependencies(const PrefabAsset& asset)
{
    for (const auto& [id, handle] : asset.references)
        m_assets.require(handle.type).release(handle);
}

bool PrefabSystem::destroy(PrefabHandle handle)
{
    auto* slot = find(handle);
    if (!slot || slot->owners)
        return false;

    if (slot->generation != std::numeric_limits<uint32_t>::max())
        m_free.push_back(handle.index);

    release_dependencies(*slot->asset);
    slot->asset.reset();
    if (slot->generation != std::numeric_limits<uint32_t>::max())
        ++slot->generation;
    return true;
}

void PrefabSystem::update()
{
    for (auto handle : m_pending_instances)
        release(handle);

    m_pending_instances.clear();
}

} // namespace omega
