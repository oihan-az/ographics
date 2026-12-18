#include <omega/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega/component_serializer/component_serialization_registry.hpp>
#include <omega/serialization/json_value.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>

#include <algorithm>
#include <stdexcept>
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

} // namespace

void EntityHierarchySerializer::validate(const EntityHierarchyDesc& desc)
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
                throw std::invalid_argument("Hierarchy parent does not exist: " + *current->parent);

            current = parent->second;
        }

        complete.insert(chain.begin(), chain.end());
    }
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

EntityHierarchyDesc EntityHierarchySerializer::capture(const EntityHierarchyEntities& members,
                                                       const EntitySystem& entities, const ComponentSystem& components,
                                                       const HierarchySystem& hierarchy,
                                                       const ComponentSerializationRegistry& registry,
                                                       const ComponentSerializationContext& context,
                                                       bool allow_external_parent)
{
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
    capture_context.write_entity = [&members](Entity entity)
    {
        const auto it = members.find(entity);
        if (it == members.end())
            throw std::invalid_argument("Component references an entity outside the hierarchy");

        return it->second;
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
        if (parent.is_valid() && members.contains(parent))
            record.parent = members.at(parent);

        // Refuse to silently discard unsupported components
        for (const auto& [type, storage] : components.storages())
        {
            if (!storage->contains(entity))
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

    validate(result);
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

        struct PendingComponent
        {
            std::type_index type;
            ComponentSerializationRegistry::ApplyComponent apply;
        };

        std::vector<std::vector<ComponentSerializationRegistry::ApplyComponent>> prepared;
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

            // Order actual components using ComponentSystem's own dependency graph
            // Missing dependencies are rejected rather than silently default-constructed
            std::unordered_set<std::type_index> ready;
            auto& ordered = prepared.emplace_back();
            ordered.reserve(pending.size());

            const auto& graph = components.dependency_graph();
            while (ordered.size() < pending.size())
            {
                const size_t previous = ordered.size();

                for (auto& request : pending)
                {
                    if (ready.contains(request.type))
                        continue;

                    const auto* node = graph.find(request.type);
                    const bool satisfied = std::all_of(
                        node->dependencies.begin(), node->dependencies.end(),
                        [&](std::type_index dependency)
                        {
                            const auto* requirement = graph.find(dependency);
                            if (!requirement->alternative)
                                return ready.contains(dependency);

                            return std::any_of(requirement->dependencies.begin(), requirement->dependencies.end(),
                                               [&](std::type_index provider) { return ready.contains(provider); });
                        });

                    if (satisfied)
                    {
                        ordered.push_back(std::move(request.apply));
                        ready.insert(request.type);
                    }
                }

                if (ordered.size() == previous)
                    throw std::invalid_argument("Missing component dependencies on hierarchy entity: " + record.id);
            }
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
            if (target_parent.is_valid() &&
                !hierarchy.set_parent(entity, target_parent, HierarchyTransformMode::KeepLocal))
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

} // namespace omega
