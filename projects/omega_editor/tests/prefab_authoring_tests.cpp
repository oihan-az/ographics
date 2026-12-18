#include <omega_editor/asset_authoring/authorers/prefab_authoring.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>
#include <omega_editor/rendering/prefab_preview_registry.hpp>

#include <omega/asset_serializer/register_asset_serializers.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/prefab/prefab_system.hpp>

#include <iostream>
#include <stdexcept>

namespace
{

using namespace omega;
using namespace omega_editor;

struct Value
{
    int number;
};

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct World
{
    EventSystem events;
    EntitySystem entities{events};
    HierarchySystem hierarchy{events, entities};
    ComponentSystem components{events, entities};
    ComponentSerializationRegistry component_serializers;
    AssetSerializationRegistry serializers;
    PrefabSystem prefabs{entities, components, hierarchy, component_serializers, serializers};

    World()
    {
        register_prefab_asset_serializer(serializers, prefabs);
        component_serializers.register_component<Value>(
            "test.value", 1, [](const Value& value) { return nlohmann::json{{"number", value.number}}; },
            [](const nlohmann::json& data) { return Value{data.at("number").get<int>()}; });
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

void test_authoring()
{
    TemporaryDirectory directory;
    PersistentAssetId id;
    {
        World world;
        ProjectAssetSystem project(world.serializers);
        AssetAuthoringRegistry authoring(project, world.serializers);
        register_prefab_authoring(authoring, world.prefabs);

        const auto root = world.entities.create_entity();
        const auto child = world.entities.create_entity();
        world.hierarchy.set_parent(child, root, HierarchyTransformMode::KeepLocal);
        world.components.add(root, Value{42});
        world.components.add(child, Value{7});
        world.update();

        bool rejected = false;
        try
        {
            capture_prefab(authoring, world.prefabs, root, "Example");
        }
        catch (const std::exception&)
        {
            rejected = true;
        }
        require(rejected, "Capture without a project was accepted");

        project.open(directory.path());
        const auto prefab = capture_prefab(authoring, world.prefabs, root, "Example");
        require(project.has_changes(), "Capture was not marked pending");
        require(world.prefabs.get(prefab)->hierarchy.entities.size() == 2, "Incomplete capture");
        const auto copy = authoring.duplicate(AssetId::from(prefab));
        require(copy != AssetId::from(prefab), "Duplicate reused the source");
        const auto copy_handle = PrefabHandle{copy.index, copy.generation};
        require(world.prefabs.get(copy_handle)->hierarchy.entities == world.prefabs.get(prefab)->hierarchy.entities,
                "Duplicate modified the hierarchy");
        authoring.rename(copy, "Renamed");
        require(world.prefabs.get(copy_handle)->name == "Renamed", "Rename did not update the asset");
        id = *project.registry().find_id(copy);
        project.save();
        require(!project.has_changes(), "Save did not clear pending state");
    }
    {
        World world;
        ProjectAssetSystem project(world.serializers);
        project.open(directory.path());
        const auto prefab = project.registry().resolve<PrefabHandle>(id);
        require(world.prefabs.get(prefab)->name == "Renamed", "Prefab did not survive reload");

        // Extract registered components without instantiating the hierarchy
        PrefabPreviewRegistry preview;
        int total = 0;
        preview.register_component<Value>([&](const Value& value, const Matrix4&, PreviewScene&)
                                          { total += value.number; });
        PreviewScene scene;
        for (const auto& entry : world.prefabs.get(prefab)->hierarchy.entities)
            preview.extract(world.component_serializers, entry.components, {}, Matrix4{1.0f}, scene);
        require(total == 49 && world.entities.entity_count() == 0, "Preview extraction modified ECS");

        const auto instance = world.prefabs.instantiate(prefab);
        world.update();
        require(instance.entities.size() == 2 && instance.roots.size() == 1, "Invalid instance");
        require(world.components.get<Value>(instance.roots.front())->number == 42, "Wrong component value");
    }
}

} // namespace

int main()
{
    try
    {
        test_authoring();
        std::cout << "Prefab authoring tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
