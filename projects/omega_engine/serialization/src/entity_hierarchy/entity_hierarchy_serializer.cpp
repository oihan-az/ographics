#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_serialization/json/json_value.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>

#include <algorithm>
#include <stdexcept>
#include <string_view>
#include <unordered_set>

namespace omega
{

namespace
{

constexpr int max_json_depth = 128;
using Json = nlohmann::json;

uint32_t read_version(const Json& value)
{
    const uint32_t version = json_uint32(value);
    if (version == 0)
        throw std::invalid_argument("Invalid serialized component version");

    return version;
}

using ApplyComponent = std::function<bool(ComponentSystem&, Entity)>;

struct PendingComponent
{
    std::type_index type;
    ApplyComponent apply;
};

std::vector<ApplyComponent> order_components(std::vector<PendingComponent> pending,
                                             const ComponentDependencyGraph& graph, const std::string& id,
                                             std::unordered_set<std::type_index> ready = {})
{
    std::vector<ApplyComponent> ordered;
    ordered.reserve(pending.size());
    const auto target_size = ready.size() + pending.size();
    while (ready.size() < target_size)
    {
        const auto count = ready.size();
        for (auto& request : pending)
        {
            if (ready.contains(request.type))
                continue;

            const auto* node = graph.find(request.type);
            const bool satisfied =
                std::all_of(node->dependencies.begin(), node->dependencies.end(),
                            [&](std::type_index dependency)
                            {
                                const auto* requirement = graph.find(dependency);
                                if (!requirement->alternative)
                                    return ready.contains(dependency);

                                return std::any_of(requirement->dependencies.begin(), requirement->dependencies.end(),
                                                   [&](std::type_index provider) { return ready.contains(provider); });
                            });
            if (!satisfied)
                continue;

            ready.insert(request.type);
            if (request.apply)
                ordered.push_back(std::move(request.apply));
        }
        if (ready.size() == count)
            throw std::invalid_argument("Missing component dependencies on hierarchy entity: " + id);
    }
    return ordered;
}

void validate_description(const EntityHierarchyDesc& desc, bool external_parents)
{
    std::unordered_map<std::string, const EntityHierarchyEntry*> records;
    records.reserve(desc.entities.size());

    for (const auto& entity : desc.entities)
    {
        if (!is_canonical_uuid(entity.id) || entity.id == nil_uuid || !records.emplace(entity.id, &entity).second)
            throw std::invalid_argument("Invalid or duplicate hierarchy entity ID: " + entity.id);

        for (const auto& [name, component] : entity.components)
        {
            if (name.empty() || component.version == 0 || !component.data.is_object())
                throw std::invalid_argument("Invalid hierarchy component: " + name);

            validate_json_payload(component.data, 5, max_json_depth);
        }
    }

    // Visit each parent chain once without recursively traversing arbitrary desc depth
    std::unordered_set<std::string> complete;
    for (const auto& entity : desc.entities)
    {
        std::unordered_set<std::string> chain;
        const EntityHierarchyEntry* current = &entity;

        while (current && !complete.contains(current->id))
        {
            if (!chain.insert(current->id).second)
                throw std::invalid_argument("Cycle in entity hierarchy: " + current->id);

            if (!current->parent)
                break;

            const auto parent = records.find(*current->parent);
            if (parent == records.end())
            {
                if (external_parents && is_canonical_uuid(*current->parent) && *current->parent != nil_uuid)
                    break;
                throw std::invalid_argument("Hierarchy parent does not exist: " + *current->parent);
            }

            current = parent->second;
        }

        complete.insert(chain.begin(), chain.end());
    }
}

} // namespace

void EntityHierarchySerializer::validate(const EntityHierarchyDesc& desc)
{
    validate_description(desc, false);
}

EntityHierarchyDesc EntityHierarchySerializer::deserialize(const Json& data)
{
    const auto& serialized_entities = data;
    if (!serialized_entities.is_array())
        throw std::invalid_argument("Hierarchy entities must be an array");

    EntityHierarchyDesc desc;
    desc.entities.reserve(serialized_entities.size());
    for (const auto& serialized : serialized_entities)
    {
        EntityHierarchyEntry entity;
        entity.id = serialized.at("id").get<std::string>();
        const auto& parent = serialized.at("parent");
        if (!parent.is_null())
            entity.parent = parent.get<std::string>();

        const auto& serialized_components = serialized.at("components");
        if (!serialized_components.is_object())
            throw std::invalid_argument("Hierarchy components must be an object");

        for (const auto& [name, component] : serialized_components.items())
        {
            entity.components.emplace(name, SerializedComponent{
                                                .version = read_version(component.at("version")),
                                                .data = component.at("data"),
                                            });
        }

        desc.entities.push_back(std::move(entity));
    }

    validate(desc);
    return desc;
}

Json EntityHierarchySerializer::serialize(const EntityHierarchyDesc& desc)
{
    validate(desc);

    Json serialized_entities = Json::array();
    for (const auto& entity : desc.entities)
    {
        Json components = Json::object();
        for (const auto& [name, component] : entity.components)
            components[name] = {{"version", component.version}, {"data", component.data}};

        Json serialized = {{"id", entity.id}, {"parent", nullptr}, {"components", std::move(components)}};
        if (entity.parent)
            serialized["parent"] = *entity.parent;

        serialized_entities.push_back(std::move(serialized));
    }

    return serialized_entities;
}

EntityHierarchyDesc EntityHierarchySerializer::capture(
    const EntityHierarchyEntities& members, const EntitySystem& entities, const ComponentSystem& components,
    const HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry,
    const ComponentSerializationContext& context, bool allow_external_parent, const ComponentFilter& include_component)
{
    const bool preserve_external = allow_external_parent && static_cast<bool>(context.write_entity);
    std::unordered_map<std::type_index, std::string> serialized_types;
    for (const auto& [name, entry] : registry.m_entries)
        serialized_types.emplace(entry.type, name);

    // Roots use ECS slot order; children retain hierarchy order
    std::vector<Entity> roots;
    for (const auto& [entity, id] : members)
    {
        if (!entities.is_alive(entity))
            throw std::invalid_argument("Hierarchy contains an entity that is not alive: " + id);

        const Entity parent = hierarchy.get_parent(entity);
        if (!parent.is_valid() || !members.contains(parent))
        {
            if (parent.is_valid() && !allow_external_parent)
                throw std::invalid_argument("Hierarchy contains an entity with a parent outside the selection: " + id);

            roots.push_back(entity);
        }
    }
    std::sort(roots.begin(), roots.end(), [](Entity left, Entity right) { return left.index < right.index; });

    auto capture_context = context;
    capture_context.write_entity = [&](Entity entity)
    {
        const auto it = members.find(entity);
        if (it != members.end())
            return it->second;
        if (preserve_external)
            return context.write_entity(entity);
        throw std::invalid_argument("Component references an entity outside the hierarchy");
    };

    EntityHierarchyDesc result;
    result.entities.reserve(members.size());
    std::vector<Entity> pending(roots.rbegin(), roots.rend());
    std::unordered_set<Entity, EntityHash> visited;

    while (!pending.empty())
    {
        const Entity entity = pending.back();
        pending.pop_back();
        if (!visited.insert(entity).second)
            throw std::runtime_error("Cycle or duplicate entity in hierarchy");

        EntityHierarchyEntry record;
        record.id = members.at(entity);
        const Entity parent = hierarchy.get_parent(entity);
        if (parent.is_valid() && (members.contains(parent) || preserve_external))
            record.parent = capture_context.write_entity(parent);

        // Refuse to silently discard unsupported components
        for (const auto& [type, storage] : components.storages())
        {
            if (!storage->contains(entity) || (include_component && !include_component(entity, type)))
                continue;

            const auto registered = serialized_types.find(type);
            if (registered == serialized_types.end())
                throw std::runtime_error(std::string("No serializer for component: ") + type.name());

            const auto& entry = registry.m_entries.at(registered->second);
            record.components.emplace(
                registered->second,
                SerializedComponent{entry.version, entry.serialize(components, entity, capture_context)});
        }

        result.entities.push_back(std::move(record));

        const auto& children = hierarchy.get_children(entity);
        for (auto it = children.rbegin(); it != children.rend(); ++it)
        {
            if (members.contains(*it))
                pending.push_back(*it);
        }
    }

    if (result.entities.size() != members.size())
        throw std::runtime_error("Not all tracked entities are reachable through the hierarchy");

    validate_description(result, preserve_external);
    return result;
}

EntityHierarchyInstance EntityHierarchySerializer::instantiate(const EntityHierarchyDesc& desc, EntitySystem& entities,
                                                               ComponentSystem& components, HierarchySystem& hierarchy,
                                                               const ComponentSerializationRegistry& registry,
                                                               const ComponentSerializationContext& context,
                                                               Entity parent)
{
    validate(desc);
    if (parent.is_valid() && !entities.is_valid(parent))
        throw std::invalid_argument("Invalid hierarchy instance parent");

    // Register the types in the existing ECS dependency graph before preparing requests
    for (const auto& record : desc.entities)
    {
        for (const auto& [name, component] : record.components)
        {
            const auto entry = registry.m_entries.find(name);
            if (entry == registry.m_entries.end())
                throw std::invalid_argument("Unknown serialized component: " + name);

            if (entry->second.version != component.version)
                throw std::invalid_argument("Unsupported serialized component version: " + name);

            entry->second.register_storage(components);
        }
    }

    EntityHierarchyInstance result;
    std::unordered_map<std::string, Entity> remapped;
    result.entities.reserve(desc.entities.size());
    remapped.reserve(desc.entities.size());
    std::vector<Entity> created;
    created.reserve(desc.entities.size());

    try
    {
        // Allocate every entity before binding parent relationships
        for (const auto& record : desc.entities)
        {
            const Entity entity = entities.create_entity();
            created.push_back(entity);
            remapped.emplace(record.id, entity);
            result.entities.emplace(entity, record.id);
        }

        auto instance_context = context;
        instance_context.read_entity = [&remapped](const std::string& id)
        {
            const auto it = remapped.find(id);
            if (it == remapped.end())
                throw std::invalid_argument("Unresolved hierarchy entity: " + id);

            return it->second;
        };

        std::vector<std::vector<ApplyComponent>> prepared;
        prepared.reserve(desc.entities.size());

        for (const auto& record : desc.entities)
        {
            std::vector<PendingComponent> pending;
            for (const auto& [name, component] : record.components)
            {
                const auto& entry = registry.m_entries.at(name);
                try
                {
                    pending.push_back({entry.type, entry.prepare(component.data, instance_context)});
                }
                catch (const std::exception& error)
                {
                    throw std::runtime_error("Invalid component '" + name + "' on entity " + record.id + ": " +
                                             error.what());
                }
            }

            prepared.push_back(order_components(std::move(pending), components.dependency_graph(), record.id));
        }

        for (size_t index = 0; index < desc.entities.size(); ++index)
        {
            const auto& record = desc.entities[index];
            const Entity entity = created[index];

            for (auto& apply : prepared[index])
            {
                if (!apply(components, entity))
                    throw std::runtime_error("Could not restore a component on entity: " + record.id);
            }

            const Entity target_parent = record.parent ? remapped.at(*record.parent) : parent;
            if (target_parent.is_valid() && !hierarchy.set_parent(entity, target_parent))
                throw std::runtime_error("Could not restore entity hierarchy: " + record.id);

            if (!record.parent)
                result.roots.push_back(entity);
        }
    }
    catch (...)
    {
        // Cancel only the creation requests from this instantiation
        for (auto it = created.rbegin(); it != created.rend(); ++it)
            entities.destroy_entity(*it);

        throw;
    }

    return result;
}

EntityHierarchyEntities EntityHierarchySerializer::reconcile(
    const EntityHierarchyDesc& current, const EntityHierarchyDesc& desired, const EntityHierarchyEntities& members,
    EntitySystem& entities, ComponentSystem& components, HierarchySystem& hierarchy,
    const ComponentSerializationRegistry& registry, const ComponentSerializationContext& context)
{
    validate_description(desired, static_cast<bool>(context.read_entity));

    using Records = std::unordered_map<std::string_view, const EntityHierarchyEntry*>;
    Records previous;
    Records target;
    for (const auto& record : current.entities)
        previous.emplace(record.id, &record);
    for (const auto& record : desired.entities)
        target.emplace(record.id, &record);

    std::unordered_map<std::string_view, Entity> mapped;
    mapped.reserve(desired.entities.size());
    std::vector<Entity> removed;
    for (const auto& [entity, id] : members)
    {
        const auto found = previous.find(id);
        if (!entities.is_valid(entity) || !entities.is_alive(entity) || found == previous.end())
            throw std::invalid_argument("Hierarchy replay needs committed scene entities");

        for (const auto& [name, _] : found->second->components)
        {
            const auto type = registry.m_entries.at(name).type;
            if (!components.dependency_graph().find(type)->operations.has(entity))
                throw std::invalid_argument("Hierarchy replay cannot run with a pending component removal");
        }
        if (target.contains(id))
            mapped.emplace(id, entity);
        else
            removed.push_back(entity);
    }

    struct EntityChanges
    {
        Entity entity;
        std::vector<ComponentSerializationRegistry::ApplyComponent> upserts;
        std::vector<std::type_index> removals;
    };

    EntityHierarchyEntities result;
    result.reserve(desired.entities.size());
    std::vector<EntityChanges> changes;
    changes.reserve(desired.entities.size());
    std::unordered_set<std::string_view> recreated;
    recreated.reserve(desired.entities.size());
    std::vector<Entity> created;
    created.reserve(desired.entities.size());
    std::unordered_map<Entity, Entity, EntityHash> parents_by_entity;
    std::vector<const EntityHierarchyEntry*> parent_first;
    parent_first.reserve(desired.entities.size());

    try
    {
        for (const auto& record : desired.entities)
        {
            if (!mapped.contains(record.id))
            {
                const auto entity = entities.create_entity();
                created.push_back(entity);
                recreated.insert(record.id);
                mapped.emplace(record.id, entity);
            }
            result.emplace(mapped.at(record.id), record.id);
        }

        const auto resolve = [&](const std::string& id)
        {
            const auto found = mapped.find(id);
            if (found != mapped.end())
                return found->second;
            if (!previous.contains(id) && context.read_entity)
            {
                const auto external = context.read_entity(id);
                if (entities.is_valid(external) && entities.is_alive(external))
                    return external;
            }
            throw std::invalid_argument("Unresolved hierarchy entity: " + id);
        };

        // Check the final parent chains across the boundary of the edit before applying component changes
        for (const auto& record : desired.entities)
            parents_by_entity.emplace(mapped.at(record.id), record.parent ? resolve(*record.parent) : Entity{});
        const std::unordered_set<Entity, EntityHash> removing(removed.begin(), removed.end());
        for (const auto entity : removed)
        {
            for (const auto child : hierarchy.get_children(entity))
            {
                if (!removing.contains(child) && !parents_by_entity.contains(child))
                    throw std::invalid_argument("Hierarchy replay would move an uncaptured child");
            }
        }

        std::unordered_set<Entity, EntityHash> checked;
        for (const auto& [entity, _] : parents_by_entity)
        {
            std::unordered_set<Entity, EntityHash> chain;
            auto ancestor = entity;
            while (ancestor.is_valid() && !checked.contains(ancestor))
            {
                if (removing.contains(ancestor) || !chain.insert(ancestor).second)
                    throw std::invalid_argument("Invalid parent chain in hierarchy replay");
                const auto next = parents_by_entity.find(ancestor);
                ancestor = next == parents_by_entity.end() ? hierarchy.get_parent(ancestor) : next->second;
            }
            checked.insert(chain.begin(), chain.end());
        }

        // Bind component references against the final identity map before changing surviving entities
        bool references_recreated = false;
        auto instance_context = context;
        instance_context.read_entity = [&](const std::string& id)
        {
            references_recreated |= recreated.contains(id);
            return resolve(id);
        };

        const auto& graph = components.dependency_graph();
        for (const auto& record : desired.entities)
        {
            const auto before = previous.find(record.id);
            const auto* old = before == previous.end() ? nullptr : before->second;
            if (old && old->components == record.components && created.empty() && removed.empty())
                continue;

            EntityChanges change{.entity = mapped.at(record.id)};
            std::vector<PendingComponent> pending;
            pending.reserve(record.components.size());

            for (const auto& [name, component] : record.components)
            {
                const auto entry = registry.m_entries.find(name);
                if (entry == registry.m_entries.end() || entry->second.version != component.version)
                    throw std::invalid_argument("Unknown or incompatible component in hierarchy replay: " + name);

                entry->second.register_storage(components);
                const bool changed = !old || !old->components.contains(name) || old->components.at(name) != component;
                ComponentSerializationRegistry::ApplyComponent apply;
                if (changed || !created.empty() || !removed.empty())
                {
                    references_recreated = false;
                    auto prepared = entry->second.prepare(component.data, instance_context);
                    if (changed || references_recreated)
                        apply = std::move(prepared);
                }
                pending.push_back({entry->second.type, std::move(apply)});
            }

            std::unordered_set<std::type_index> removed_types;
            if (old)
            {
                for (const auto& [name, _] : old->components)
                {
                    if (!record.components.contains(name))
                        removed_types.insert(registry.m_entries.at(name).type);
                }
            }

            // Components outside the record can satisfy prerequisites while retaining their state
            std::unordered_set<std::type_index> existing;
            if (old)
            {
                for (const auto& [type, storage] : components.storages())
                {
                    if (storage->contains(change.entity) && !removed_types.contains(type))
                        existing.insert(type);
                }
                for (const auto& [type, _] : pending)
                    existing.erase(type);
            }
            change.upserts = order_components(std::move(pending), graph, record.id, std::move(existing));

            for (auto type : removed_types)
            {
                for (auto dependant : graph.removal_order(type, change.entity))
                {
                    if (!removed_types.contains(dependant))
                        throw std::invalid_argument("Hierarchy replay would remove an uncaptured component");
                    if (std::find(change.removals.begin(), change.removals.end(), dependant) == change.removals.end())
                        change.removals.push_back(dependant);
                }
            }

            if (!change.upserts.empty() || !change.removals.empty())
                changes.push_back(std::move(change));
        }

        std::unordered_set<std::string_view> ordered;
        std::vector<const EntityHierarchyEntry*> parents;
        for (const auto& record : desired.entities)
        {
            for (auto* item = &record; item && !ordered.contains(item->id);
                 item = item->parent && target.contains(*item->parent) ? target.at(*item->parent) : nullptr)
                parents.push_back(item);

            for (auto it = parents.rbegin(); it != parents.rend(); ++it)
            {
                ordered.insert((*it)->id);
                parent_first.push_back(*it);
            }
            parents.clear();
        }
    }
    catch (...)
    {
        for (const auto entity : created)
            entities.destroy_entity(entity);
        throw;
    }

    for (auto& change : changes)
    {
        for (auto& upsert : change.upserts)
        {
            if (!upsert(components, change.entity))
                throw std::logic_error("Could not apply prepared hierarchy component");
        }
        for (auto type : change.removals)
        {
            if (!components.dependency_graph().find(type)->operations.remove(change.entity))
                throw std::logic_error("Could not remove prepared hierarchy component");
        }
    }

    // Explicitly reparent surviving children before queuing deletion of their old parents
    // These requests preserve the restored local transforms
    for (const auto* record : parent_first)
    {
        const auto entity = mapped.at(record->id);
        const auto parent = parents_by_entity.at(entity);
        if (hierarchy.get_parent(entity) == parent)
            continue;
        const auto result = parent.is_valid() ? hierarchy.set_parent(entity, parent) : hierarchy.clear_parent(entity);
        if (!result)
            throw std::logic_error("Could not apply prepared hierarchy relationship");
    }

    for (const auto entity : removed)
        entities.destroy_entity(entity);
    return result;
}

} // namespace omega
