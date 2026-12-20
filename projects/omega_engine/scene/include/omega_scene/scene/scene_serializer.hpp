#ifndef OMEGA_SCENE_SERIALIZER_HPP
#define OMEGA_SCENE_SERIALIZER_HPP

#include <omega_scene/scene/scene.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>
#include <omega_scene/scene/scene_desc.hpp>

#include <filesystem>

namespace omega
{

class ComponentSerializationRegistry;
class ComponentSystem;
class EntitySystem;
class HierarchySystem;

class SceneSerializer
{
  public:
    static SceneDesc load(const std::filesystem::path& path);
    static void save(const std::filesystem::path& path, const SceneDesc& scene);

    // Capture only the explicitly tracked entities, after committed ECS updates
    static SceneDesc capture(const Scene& scene, const EntitySystem& entities, const ComponentSystem& components,
                             const HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry,
                             const ComponentSerializationContext& context = {});

    static void reconcile(Scene& scene, const SceneDesc& current, const SceneDesc& desired,
                          const std::unordered_map<Entity, std::string, EntityHash>& members, EntitySystem& entities,
                          ComponentSystem& components, HierarchySystem& hierarchy,
                          const ComponentSerializationRegistry& registry,
                          const ComponentSerializationContext& context = {});

    // Queue creation through the normal ECS APIs; the caller advances the engine normally
    // Existing entities are not modified; all component payloads are decoded before component requests
    static Scene instantiate(const SceneDesc& scene, EntitySystem& entities, ComponentSystem& components,
                             HierarchySystem& hierarchy, const ComponentSerializationRegistry& registry,
                             const ComponentSerializationContext& context = {});
};

} // namespace omega

#endif // OMEGA_SCENE_SERIALIZER_HPP
