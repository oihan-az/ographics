#include <omega/core/event/event_system.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/name.hpp>
#include <omega_scene/name/name_serializer.hpp>
#include <omega_scene/prefab/prefab_asset_persistence.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_serializer.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>

#include <iostream>
#include <stdexcept>

namespace
{

using namespace omega;

struct World
{
    EventSystem events;
    EntitySystem entities{events};
    ComponentSystem components{events, entities};
    HierarchySystem hierarchy{events, entities};
    ComponentSerializationRegistry component_serializers;
    AssetSerializationRegistry asset_serializers;
    PrefabSystem prefabs{entities, components, hierarchy, component_serializers, asset_serializers};

    World()
    {
        register_name_serializer(component_serializers);
        register_transform_serializer(component_serializers);
        register_prefab_asset_serializer(asset_serializers, prefabs);
    }

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        hierarchy.update();
        components.update();
        prefabs.update();
    }
};

void test_headless_scene()
{
    World source;
    const auto entity = source.entities.create_entity();
    source.components.add(entity, Name{"Example"});
    source.components.add(entity, Transform{.position = {2.0f, 0.0f, 0.0f}});
    source.update();

    Scene scene;
    scene.track(entity);
    const auto desc = SceneSerializer::capture(scene, source.entities, source.components, source.hierarchy,
                                               source.component_serializers);
    TemporaryDirectory directory;
    const auto path = directory.path() / "example.scene";
    SceneSerializer::save(path, desc);

    World target;
    const auto loaded = SceneSerializer::instantiate(SceneSerializer::load(path), target.entities, target.components,
                                                     target.hierarchy, target.component_serializers);
    target.update();
    if (loaded.entities().size() != 1)
        throw std::runtime_error("Expected one loaded entity");

    const auto prefab = target.prefabs.capture(loaded.entities().begin()->first, "Example prefab");
    const auto instance = target.prefabs.instantiate(prefab);
    target.update();
    if (instance.roots.size() != 1)
        throw std::runtime_error("Expected one prefab instance root");

    const auto* name = target.components.get<Name>(instance.roots.front());
    const auto* transform = target.components.get<Transform>(instance.roots.front());
    if (!name || name->value != "Example" || !transform || transform->position.x != 2.0f)
        throw std::runtime_error("Headless scene and prefab roundtrip lost component data");
}

} // namespace

int main()
{
    try
    {
        test_headless_scene();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
