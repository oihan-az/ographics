#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>
#include <omega/core/event/event_system.hpp>
#include <algorithm>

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

    asset.hierarchy = EntityHierarchySerializer::capture(
        members, m_entities, m_components, m_hierarchy, m_component_serializers, context, true,
        [](Entity, std::type_index type) { return type != typeid(PrefabConnection) && type != typeid(PrefabMember); });
    return create(std::move(asset));
}

EntityHierarchyInstance PrefabSystem::instantiate(PrefabHandle handle, Entity parent, bool linked)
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

    const auto instance_id = linked ? generate_uuid() : std::string{};
    // Retain the prefab until deferred components have acquired their asset references
    m_pending_instances.push_back(handle);
    if (!retain(handle))
    {
        m_pending_instances.pop_back();
        throw std::invalid_argument("Could not retain prefab for instantiation");
    }

    EntityHierarchyInstance instance;
    try
    {
        instance = EntityHierarchySerializer::instantiate(asset->hierarchy, m_entities, m_components, m_hierarchy,
                                                          m_component_serializers, context, parent);
        if (linked)
        {
            for (const auto& [entity, node] : instance.entities)
                if (!m_components.add(entity, PrefabMember{instance_id, node}))
                    throw std::runtime_error("Could not track a linked prefab entity");
            if (!m_components.add(instance.roots.front(), PrefabConnection{handle, instance_id, asset->revision}))
                throw std::runtime_error("Could not connect prefab instance");
        }
        return instance;
    }
    catch (...)
    {
        for (const auto& [entity, _] : instance.entities)
            m_entities.destroy_entity(entity);
        m_pending_instances.pop_back();
        release(handle);
        throw;
    }
}

bool PrefabSystem::set_properties(PrefabHandle handle, const EntityHierarchyDesc& expected, EntityHierarchyDesc edited)
{
    const auto* asset = get(handle);
    if (!asset || asset->hierarchy != expected)
        return false;
    auto replacement = *asset;
    replacement.hierarchy = std::move(edited);
    return set_content(handle, *asset, std::move(replacement));
}

bool PrefabSystem::set_content(PrefabHandle handle, const PrefabAsset& expected, PrefabAsset edited)
{
    auto* record = m_prefabs.get(handle);
    if (!record || record->asset.hierarchy != expected.hierarchy || record->asset.references != expected.references ||
        expected.hierarchy.entities.size() != edited.hierarchy.entities.size())
        return false;

    if (edited.hierarchy == expected.hierarchy && edited.references == expected.references)
        return true;
    if (record->asset.revision == std::numeric_limits<uint64_t>::max())
        throw std::overflow_error("Prefab revision exhausted");

    EntityHierarchySerializer::validate(edited.hierarchy);
    std::unordered_map<std::string, const EntityHierarchyEntry*> previous;
    for (const auto& entry : expected.hierarchy.entities)
        previous.emplace(entry.id, &entry);

    const auto revision = record->asset.revision + 1;
    auto revisions = record->asset.component_revisions;
    for (const auto& after : edited.hierarchy.entities)
    {
        const auto old_node = previous.find(after.id);
        if (old_node == previous.end() || old_node->second->parent != after.parent)
            return false;

        const auto& before = old_node->second->components;
        for (const auto& [key, value] : after.components)
        {
            if (key == "omega.prefab_connection" || key == "omega.prefab_member")
                return false;
            const auto old = before.find(key);
            if (old == before.end() || old->second != value)
                revisions[after.id][key] = revision;
        }
        for (const auto& [key, _] : before)
            if (!after.components.contains(key))
                revisions[after.id][key] = revision;
    }

    // Reference IDs already in use keep their meaning across revisions
    for (const auto& [id, asset] : edited.references)
    {
        if (asset == ErasedHandle::from(handle))
            throw std::invalid_argument("A prefab cannot reference itself");
        if (const auto old = expected.references.find(id); old != expected.references.end() && old->second != asset)
            throw std::invalid_argument("Cannot rebind an existing prefab reference ID");
    }

    EventSystem events;
    EntitySystem entities(events);
    ComponentSystem components(events, entities);
    HierarchySystem hierarchy(events, entities);
    ComponentSerializationContext context{.read_asset = [&](const std::string& id)
                                          {
                                              return edited.references.at(id);
                                          }};
    EntityHierarchySerializer::instantiate(edited.hierarchy, entities, components, hierarchy, m_component_serializers,
                                           context);

    std::vector<ErasedHandle> retained;
    retained.reserve(edited.references.size());
    try
    {
        for (const auto& [_, asset] : edited.references)
        {
            const auto& serializer = m_assets.require(asset.type);
            if (!serializer.inspect(asset) || !serializer.retain(asset))
                throw std::invalid_argument("Unavailable prefab dependency");
            retained.push_back(asset);
        }
    }
    catch (...)
    {
        for (const auto asset : retained)
            m_assets.require(asset.type).release(asset);
        throw;
    }

    release_dependencies(record->asset);
    record->asset.hierarchy = std::move(edited.hierarchy);
    record->asset.references = std::move(edited.references);
    record->asset.component_revisions = std::move(revisions);
    record->asset.revision = revision;
    return true;
}

void PrefabSystem::synchronize_connections()
{
    std::unordered_map<std::string, Entity> outdated;
    for (const auto root : m_components.entities_with<PrefabConnection>())
    {
        if (!m_entities.is_alive(root) || !m_components.has_requested<PrefabConnection>(root))
            continue;

        const auto& connection = *m_components.get<PrefabConnection>(root);
        if (const auto* asset = get(connection.prefab); asset && connection.applied_revision != asset->revision)
            outdated.emplace(connection.instance, root);
    }
    if (outdated.empty())
        return;

    std::unordered_map<std::string, std::unordered_map<std::string, Entity>> members;
    for (const auto entity : m_components.entities_with<PrefabMember>())
    {
        if (!m_entities.is_alive(entity) || !m_components.has_requested<PrefabMember>(entity))
            continue;

        const auto& member = *m_components.get<PrefabMember>(entity);
        if (outdated.contains(member.instance))
            members[member.instance].emplace(member.node, entity);
    }

    for (const auto& [instance, root] : outdated)
    {
        auto& connection = *m_components.get<PrefabConnection>(root);
        const auto& asset = *get(connection.prefab);
        const auto mapped = members.find(instance);
        if (mapped == members.end())
            continue;

        const ComponentSerializationContext context{
            .read_asset = [&](const std::string& id) { return asset.references.at(id); },
            .read_entity =
                [&](const std::string& id)
            {
                const auto entity = mapped->second.find(id);
                return entity != mapped->second.end() ? entity->second : Entity{};
            }};
        using Apply = std::function<bool(ComponentSystem&, Entity)>;
        struct Change
        {
            Entity entity;
            std::type_index type;
            Apply apply;
        };
        std::vector<Change> writes;
        std::vector<std::pair<Entity, std::type_index>> removals;
        const auto types = m_component_serializers.registered_types();
        for (const auto& node : asset.hierarchy.entities)
        {
            const auto entity = mapped->second.find(node.id);
            const auto revisions = asset.component_revisions.find(node.id);
            if (entity == mapped->second.end() || revisions == asset.component_revisions.end())
                continue;
            for (const auto& [key, revision] : revisions->second)
            {
                if (revision <= connection.applied_revision)
                    continue;
                if (const auto value = node.components.find(key); value != node.components.end())
                    writes.push_back(
                        {entity->second, types.at(key),
                         m_component_serializers.prepare_component(key, value->second, context, &m_components)});
                else if (const auto type = types.find(key); type != types.end())
                    removals.emplace_back(entity->second, type->second);
            }
        }

        const auto& graph = m_components.dependency_graph();
        for (const auto& [entity, type] : removals)
            if (graph.find(type))
                for (const auto removed : graph.removal_order(type, entity))
                    if (const auto* node = graph.find(removed); node && node->operations.has(entity))
                        node->operations.remove(entity);

        while (!writes.empty())
        {
            const auto size = writes.size();
            std::erase_if(writes,
                          [&](auto& change)
                          {
                              if (!graph.unsatisfied_alternatives(change.type, change.entity).empty())
                                  return false;
                              if (!change.apply(m_components, change.entity))
                                  throw std::runtime_error("Could not update a linked prefab component");
                              return true;
                          });
            if (writes.size() == size)
                throw std::runtime_error("Could not satisfy linked prefab component dependencies");
        }

        connection.applied_revision = asset.revision;
    }
}

bool PrefabSystem::rename(PrefabHandle handle, std::string name)
{
    auto* record = m_prefabs.get(handle);
    if (!record)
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
    for (const auto entity : m_components.entities_with<PrefabConnection>())
        if (m_entities.is_alive(entity) && m_components.has_requested<PrefabConnection>(entity) &&
            m_components.get<PrefabConnection>(entity)->prefab == handle)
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
