#include <omega/scene/scene_serializer.hpp>
#include <omega/component_serializer/component_serialization_registry.hpp>
#include <omega/serialization/json_value.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>

namespace omega
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr size_t max_scene_file_size = 128 * 1024 * 1024;
constexpr int max_json_depth = 128;

using Json = nlohmann::json;

void validate_payload(const Json& value, int depth = 5)
{
    if (depth > max_json_depth)
        throw std::invalid_argument("Scene component payload is nested too deeply");

    if (value.is_number_float() && !std::isfinite(value.get<double>()))
        throw std::invalid_argument("Scene component contains a non-finite number");

    if (value.is_discarded() || value.is_binary())
        throw std::invalid_argument("Scene component contains a non-JSON value");

    if (value.is_structured())
    {
        for (const auto& child : value)
            validate_payload(child, depth + 1);
    }
}

void validate_scene(const SceneDesc& scene)
{
    std::unordered_map<std::string, const SceneEntityDesc*> records;
    records.reserve(scene.entities.size());

    for (const auto& entity : scene.entities)
    {
        if (!is_canonical_uuid(entity.id) || entity.id == nil_uuid || !records.emplace(entity.id, &entity).second)
            throw std::invalid_argument("Invalid or duplicate scene entity ID: " + entity.id);

        for (const auto& [name, component] : entity.components)
        {
            if (name.empty() || component.version == 0 || !component.data.is_object())
                throw std::invalid_argument("Invalid scene component: " + name);

            validate_payload(component.data);
        }
    }

    // Visit each parent chain once without recursively traversing arbitrary scene depth
    std::unordered_set<std::string> complete;
    for (const auto& entity : scene.entities)
    {
        std::unordered_set<std::string> chain;
        const SceneEntityDesc* current = &entity;

        while (current && !complete.contains(current->id))
        {
            if (!chain.insert(current->id).second)
                throw std::invalid_argument("Cycle in scene hierarchy: " + current->id);

            if (!current->parent)
                break;

            const auto parent = records.find(*current->parent);
            if (parent == records.end())
                throw std::invalid_argument("Scene parent does not exist: " + *current->parent);

            current = parent->second;
        }

        complete.insert(chain.begin(), chain.end());
    }
}

uint32_t read_version(const Json& value)
{
    const uint32_t version = json_uint32(value);
    if (version == 0)
        throw std::invalid_argument("Invalid scene format or component version");

    return version;
}

} // namespace

SceneDesc SceneSerializer::load(const std::filesystem::path& path)
{
    try
    {
        // The standard parser otherwise silently replaces duplicate object keys
        std::vector<std::unordered_set<std::string>> object_keys;
        const auto parse_callback = [&](int depth, Json::parse_event_t event, Json& value)
        {
            if (depth > max_json_depth)
                throw std::invalid_argument("Scene document is nested too deeply");

            if (event == Json::parse_event_t::object_start)
                object_keys.emplace_back();
            else if (event == Json::parse_event_t::object_end)
                object_keys.pop_back();
            else if (event == Json::parse_event_t::key && !object_keys.back().insert(value.get<std::string>()).second)
                throw std::invalid_argument("Duplicate JSON object key in scene document: " + value.get<std::string>());

            return true;
        };

        const auto document = Json::parse(read_text_file(path, max_scene_file_size), parse_callback);
        if (read_version(document.at("format_version")) != format_version)
            throw std::runtime_error("Unsupported scene format version");

        const auto& serialized_entities = document.at("entities");
        if (!serialized_entities.is_array())
            throw std::invalid_argument("Scene entities must be an array");

        SceneDesc scene;
        scene.entities.reserve(serialized_entities.size());
        for (const auto& serialized : serialized_entities)
        {
            SceneEntityDesc entity;
            entity.id = serialized.at("id").get<std::string>();
            const auto& parent = serialized.at("parent");
            if (!parent.is_null())
                entity.parent = parent.get<std::string>();

            const auto& serialized_components = serialized.at("components");
            if (!serialized_components.is_object())
                throw std::invalid_argument("Scene components must be an object");

            for (const auto& [name, component] : serialized_components.items())
            {
                entity.components.emplace(name, SerializedComponent{
                                                    .version = read_version(component.at("version")),
                                                    .data = component.at("data"),
                                                });
            }

            scene.entities.push_back(std::move(entity));
        }

        validate_scene(scene);
        return scene;
    }
    catch (const Json::exception& error)
    {
        throw std::runtime_error(std::string("Invalid scene document: ") + error.what());
    }
}

void SceneSerializer::save(const std::filesystem::path& path, const SceneDesc& scene)
{
    validate_scene(scene);

    Json serialized_entities = Json::array();
    for (const auto& entity : scene.entities)
    {
        Json components = Json::object();
        for (const auto& [name, component] : entity.components)
            components[name] = {{"version", component.version}, {"data", component.data}};

        Json serialized = {{"id", entity.id}, {"parent", nullptr}, {"components", std::move(components)}};
        if (entity.parent)
            serialized["parent"] = *entity.parent;

        serialized_entities.push_back(std::move(serialized));
    }

    const Json document = {{"format_version", format_version}, {"entities", std::move(serialized_entities)}};
    const std::string contents = document.dump(4) + '\n';
    if (contents.size() > max_scene_file_size)
        throw std::runtime_error("Scene exceeds the supported file size");

    AtomicFileWriter writer(path);
    writer.stream() << contents;
    writer.commit();
}

SceneDesc SceneSerializer::capture(const Scene& scene, const EntitySystem& entities, const ComponentSystem& components,
                                   const HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry)
{
    std::unordered_map<std::type_index, std::string> serialized_types;
    for (const auto& [name, entry] : registry.m_entries)
        serialized_types.emplace(entry.type, name);

    // Roots use ECS slot order; children retain hierarchy order
    std::vector<Entity> roots;
    for (const auto& [entity, id] : scene.entities())
    {
        if (!entities.is_alive(entity))
            throw std::invalid_argument("Scene contains an entity that is not alive: " + id);

        const Entity parent = hierarchy.get_parent(entity);
        if (!parent.is_valid())
            roots.push_back(entity);
        else if (!scene.entities().contains(parent))
            throw std::invalid_argument("Scene contains an entity with a parent outside the scene: " + id);
    }
    std::sort(roots.begin(), roots.end(), [](Entity left, Entity right) { return left.index < right.index; });

    SceneDesc result;
    result.entities.reserve(scene.entities().size());
    std::vector<Entity> pending(roots.rbegin(), roots.rend());
    std::unordered_set<Entity, EntityHash> visited;

    while (!pending.empty())
    {
        const Entity entity = pending.back();
        pending.pop_back();
        if (!visited.insert(entity).second)
            throw std::runtime_error("Cycle or duplicate entity in scene hierarchy");

        SceneEntityDesc record;
        record.id = scene.entities().at(entity);
        const Entity parent = hierarchy.get_parent(entity);
        if (parent.is_valid())
            record.parent = scene.entities().at(parent);

        // Refuse to silently discard unsupported components
        for (const auto& [type, storage] : components.storages())
        {
            if (!storage->contains(entity))
                continue;

            const auto registered = serialized_types.find(type);
            if (registered == serialized_types.end())
                throw std::runtime_error(std::string("No serializer for component: ") + type.name());

            const auto& entry = registry.m_entries.at(registered->second);
            record.components.emplace(registered->second,
                                      SerializedComponent{entry.version, entry.serialize(components, entity)});
        }

        result.entities.push_back(std::move(record));

        const auto& children = hierarchy.get_children(entity);
        for (auto it = children.rbegin(); it != children.rend(); ++it)
        {
            if (scene.entities().contains(*it))
                pending.push_back(*it);
        }
    }

    if (result.entities.size() != scene.entities().size())
        throw std::runtime_error("Not all tracked entities are reachable through the scene hierarchy");

    validate_scene(result);
    return result;
}

Scene SceneSerializer::instantiate(const SceneDesc& scene, EntitySystem& entities, ComponentSystem& components,
                                   HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry)
{
    validate_scene(scene);

    // Register the types in the existing ECS dependency graph before preparing requests
    for (const auto& record : scene.entities)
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

    struct PendingComponent
    {
        std::type_index type;
        ComponentSerializationRegistry::ApplyComponent apply;
    };

    std::vector<std::vector<ComponentSerializationRegistry::ApplyComponent>> prepared;
    prepared.reserve(scene.entities.size());

    for (const auto& record : scene.entities)
    {
        std::vector<PendingComponent> pending;
        for (const auto& [name, component] : record.components)
        {
            const auto& entry = registry.m_entries.at(name);
            try
            {
                pending.push_back({entry.type, entry.prepare(component.data)});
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
                throw std::invalid_argument("Missing component dependencies on scene entity: " + record.id);
        }
    }

    Scene result;
    std::unordered_map<std::string, Entity> remapped;
    result.m_entities.reserve(scene.entities.size());
    remapped.reserve(scene.entities.size());
    std::vector<Entity> created;
    created.reserve(scene.entities.size());

    try
    {
        // Allocate every entity before binding parent relationships
        for (const auto& record : scene.entities)
        {
            const Entity entity = entities.create_entity();
            created.push_back(entity);
            remapped.emplace(record.id, entity);
            result.m_entities.emplace(entity, record.id);
        }

        for (size_t index = 0; index < scene.entities.size(); ++index)
        {
            const auto& record = scene.entities[index];
            const Entity entity = created[index];

            for (auto& apply : prepared[index])
            {
                if (!apply(components, entity))
                    throw std::runtime_error("Could not restore a component on entity: " + record.id);
            }

            if (record.parent &&
                !hierarchy.set_parent(entity, remapped.at(*record.parent), HierarchyTransformMode::KeepLocal))
                throw std::runtime_error("Could not restore scene hierarchy: " + record.id);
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
