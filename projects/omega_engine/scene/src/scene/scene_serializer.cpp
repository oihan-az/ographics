#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>

#include <stdexcept>

namespace omega
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr size_t max_scene_file_size = 128 * 1024 * 1024;
constexpr int max_json_depth = 128;

} // namespace

SceneDesc SceneSerializer::load(const std::filesystem::path& path)
{
    try
    {
        const auto document = parse_json_document(read_text_file(path, max_scene_file_size), max_json_depth);
        if (json_uint32(document.at("format_version")) != format_version)
            throw std::runtime_error("Unsupported scene format version");

        return EntityHierarchySerializer::deserialize(document.at("entities"));
    }
    catch (const nlohmann::json::exception& error)
    {
        throw std::runtime_error(std::string("Invalid scene document: ") + error.what());
    }
}

void SceneSerializer::save(const std::filesystem::path& path, const SceneDesc& scene)
{
    const nlohmann::json document = {{"format_version", format_version},
                                     {"entities", EntityHierarchySerializer::serialize(scene)}};
    const std::string contents = document.dump(4) + '\n';
    if (contents.size() > max_scene_file_size)
        throw std::runtime_error("Scene exceeds the supported file size");

    AtomicFileWriter writer(path);
    writer.stream() << contents;
    writer.commit();
}

SceneDesc SceneSerializer::capture(const Scene& scene, const EntitySystem& entities, const ComponentSystem& components,
                                   const HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry,
                                   const ComponentSerializationContext& context)
{
    return EntityHierarchySerializer::capture(scene.entities(), entities, components, hierarchy, registry, context);
}

void SceneSerializer::reconcile(Scene& scene, const SceneDesc& current, const SceneDesc& desired,
                                const EntityHierarchyEntities& members, EntitySystem& entities,
                                ComponentSystem& components, HierarchySystem& hierarchy,
                                const ComponentSerializationRegistry& registry,
                                const ComponentSerializationContext& context)
{
    auto restored = EntityHierarchySerializer::reconcile(current, desired, members, entities, components, hierarchy,
                                                         registry, context);
    for (const auto& [entity, _] : members)
    {
        if (!restored.contains(entity))
            scene.untrack(entity);
    }
    scene.m_entities.merge(restored);
}

Scene SceneSerializer::instantiate(const SceneDesc& scene, EntitySystem& entities, ComponentSystem& components,
                                   HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry,
                                   const ComponentSerializationContext& context)
{
    auto instance = EntityHierarchySerializer::instantiate(scene, entities, components, hierarchy, registry, context);
    Scene result;
    result.m_entities = std::move(instance.entities);
    return result;
}

} // namespace omega
