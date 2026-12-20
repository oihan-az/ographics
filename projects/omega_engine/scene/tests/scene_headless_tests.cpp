#include <omega/core/event/event_system.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/name.hpp>
#include <omega_scene/name/name_serializer.hpp>
#include <omega_scene/prefab/prefab_asset_persistence.hpp>
#include <omega_scene/prefab/prefab_connection.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_serializer.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>

#include <algorithm>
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
        register_prefab_connection_serializers(component_serializers);
        register_prefab_asset_serializer(asset_serializers, prefabs);
    }

    void update()
    {
        prefabs.synchronize_connections();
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

void test_linked_prefab()
{
    struct TestValue
    {
        int value;
    };

    World world;
    world.component_serializers.register_component<TestValue>(
        "test.value", 1, [](const TestValue& value) { return nlohmann::json{{"value", value.value}}; },
        [](const nlohmann::json& data) { return TestValue{data.at("value").get<int>()}; });
    const auto source = world.entities.create_entity();
    const auto child = world.entities.create_entity();
    world.components.add(source, Name{"Source"});
    world.components.add(child, Name{"Child"});
    world.components.add(child, TestValue{2});
    world.components.add(child, Transform{.position = {2.0f, 0.0f, 0.0f}});
    world.hierarchy.set_parent(child, source);
    world.update();

    const auto prefab = world.prefabs.capture(source, "Linked prefab");
    const auto first = world.prefabs.instantiate(prefab, {}, true);
    const auto second = world.prefabs.instantiate(prefab, {}, true);
    world.update();

    const auto first_root = first.roots.front();
    const auto second_root = second.roots.front();
    const auto first_child = world.hierarchy.get_children(first_root).front();
    const auto second_child = world.hierarchy.get_children(second_root).front();
    if (world.prefabs.destroy(prefab))
        throw std::runtime_error("Destroyed prefab with connected instances");
    world.components.remove<PrefabConnection>(second_root);
    world.update();

    const auto before = world.prefabs.get(prefab)->hierarchy;
    auto after = before;
    auto id = first.entities.at(first_child);
    auto entry = std::ranges::find(after.entities, id, &EntityHierarchyEntry::id);
    entry->components.erase("omega.transform");
    entry->components.at("test.value").data["value"] = 12;
    world.component_serializers.encode_component(entry->components, Transform{.position = {12.0f, 0.0f, 0.0f}});
    if (!world.prefabs.set_properties(prefab, before, after))
        throw std::runtime_error("Could not edit prefab");
    world.update();
    if (world.components.get<Transform>(first_child)->position.x != 12.0f ||
        world.components.get<Transform>(second_child)->position.x != 2.0f ||
        world.components.get<TestValue>(first_child)->value != 12 ||
        world.components.get<TestValue>(second_child)->value != 2 ||
        world.hierarchy.get_parent(first_child) != first_root)
        throw std::runtime_error("Prefab changes failed to reach just the connected instance");

    ComponentSerializationContext link_context{.write_asset =
                                                   [prefab](ErasedHandle asset)
                                               {
                                                   if (asset != ErasedHandle::from(prefab))
                                                       throw std::runtime_error("Unexpected scene asset");
                                                   return std::string("8a630944-f85a-49e9-af44-aac4b51b289f");
                                               },
                                               .read_asset =
                                                   [prefab](const auto&)
                                               {
                                                   return ErasedHandle::from(prefab);
                                               }};
    Scene scene;
    scene.track(first_root);
    scene.track(first_child);
    const auto saved = SceneSerializer::capture(scene, world.entities, world.components, world.hierarchy,
                                                world.component_serializers, link_context);
    world.entities.destroy_hierarchy(first_root, world.hierarchy);
    world.update();
    if (!world.prefabs.set_properties(prefab, after, before))
        throw std::runtime_error("Could not undo prefab edit");
    const auto loaded = SceneSerializer::instantiate(saved, world.entities, world.components, world.hierarchy,
                                                     world.component_serializers, link_context);
    world.update();
    world.update();
    for (const auto& [entity, _] : loaded.entities())
    {
        if (world.components.has<Transform>(entity) && world.components.get<Transform>(entity)->position.x != 2.0f)
            throw std::runtime_error("Loaded prefab connection did not refresh a stale instance");
    }
}

void test_linked_component_edits()
{
    World world;
    const auto source = world.entities.create_entity();
    world.components.add(source, Name{"Template root"});
    world.update();
    const auto handle = world.prefabs.capture(source, "Template");
    const auto instance = world.prefabs.instantiate(handle, {}, true);
    world.update();
    const auto root = instance.roots.front();

    const auto before = *world.prefabs.get(handle);
    auto after = before;
    world.component_serializers.encode_component(after.hierarchy.entities.front().components, Transform{});
    after.hierarchy.entities.front().components.erase("omega.name");
    if (!world.prefabs.set_content(handle, before, after))
        throw std::runtime_error("Could not change prefab component membership");
    world.update();
    if (!world.components.has<Transform>(root) || world.components.has<Name>(root))
        throw std::runtime_error("Component membership did not propagate");
    if (!world.prefabs.set_content(handle, after, before))
        throw std::runtime_error("Could not undo prefab component membership");
    world.update();
    if (world.components.has<Transform>(root) || !world.components.has<Name>(root))
        throw std::runtime_error("Undo did not restore linked component membership");
}

} // namespace

int main()
{
    try
    {
        test_headless_scene();
        test_linked_prefab();
        test_linked_component_edits();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
