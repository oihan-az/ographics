#include <omega_editor/project/module_usage.hpp>
#include <omega_editor/scene/scene_document.hpp>

#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/core/uuid.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_project/project_system.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>

#include <array>
#include <iostream>
#include <stdexcept>

namespace
{

struct TestComponent
{
    int value = 0;
};

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

} // namespace

int main()
{
    try
    {
        namespace fs = std::filesystem;
        using namespace omega;
        using namespace omega_editor;

        TemporaryDirectory directory(fs::temp_directory_path());
        ProjectSystem projects;
        const auto& project = projects.create({.name = "Module Usage", .location = directory.path()});

        EventSystem events;
        EntitySystem entities(events);
        ComponentSystem components(events, entities);
        HierarchySystem hierarchy(events, entities);
        ComponentSerializationRegistry component_serializers;
        AssetSerializationRegistry asset_serializers;
        PrefabSystem prefabs(entities, components, hierarchy, component_serializers, asset_serializers);
        PersistentAssetRegistry registry;
        SceneDocument scene(entities, components, hierarchy, component_serializers);

        const std::array modules{
            ModuleTypes{"test.component", {{"test.value", typeid(TestComponent)}}, {}},
            ModuleTypes{"test.asset", {}, {"test.asset.type"}},
            ModuleTypes{"test.unused", {}, {}},
        };
        const auto locked = [&]
        {
            return find_used_modules(modules, components, scene, registry, prefabs, project);
        };

        require(locked().empty(), "Empty project locked a module");

        const auto entity = entities.create_entity();
        components.add(entity, TestComponent{});
        events.swap_all_buffers();
        entities.update();
        components.update();
        require(locked().contains("test.component"), "Live component did not lock its module");
        scene.exclude(entity);
        require(locked().empty(), "Editor-owned entity locked a module");

        SceneDesc saved;
        saved.entities.push_back({.id = generate_uuid(), .components = {{"test.value", {}}}});
        const auto saved_path = project.scenes_directory() / "Nested" / "Other.scene";
        fs::create_directories(saved_path.parent_path());
        SceneSerializer::save(saved_path, saved);
        require(locked().contains("test.component"), "A closed scene did not lock its module");
        fs::remove(saved_path);

        const auto prefab = prefabs.create({.name = "Live prefab", .hierarchy = saved});
        require(locked().contains("test.component"), "Live prefab did not lock its component module");
        prefabs.destroy(prefab);
        require(locked().empty(), "Destroyed prefab locked a module");

        registry.put({.id = generate_uuid(),
                      .type = "prefab",
                      .name = "Saved prefab",
                      .data = {{"entities", EntityHierarchySerializer::serialize(saved)}}});
        require(locked().contains("test.component"), "Saved prefab did not lock its component module");

        registry.put({.id = generate_uuid(), .type = "test.asset.type", .name = "Test asset", .pending = true});
        const auto locks = locked();
        require(locks.contains("test.asset"), "Pending project asset did not lock its module");
        require(!locks.contains("test.unused"), "Unused module was locked");

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
