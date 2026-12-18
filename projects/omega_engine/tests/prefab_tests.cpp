#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_scene/prefab/prefab_asset_persistence.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>
#include <omega/project/assets/project_asset_system.hpp>

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{

using namespace omega;

struct TestAssetTag;
using TestHandle = Handle<TestAssetTag>;

struct Link
{
    Entity target;
    TestHandle asset;
    int value;
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename F> void reject(F&& action)
{
    try
    {
        action();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected rejection");
}

struct TestAssets
{
    TestHandle handle{4, 1};
    uint32_t owners = 0;
    bool available = true;

    void register_serializer(AssetSerializationRegistry& registry)
    {
        AssetSerializer<TestHandle> entry;
        entry.inspect = [this](TestHandle h) -> std::optional<AssetRuntimeState>
        {
            if (!available || h != handle)
                return std::nullopt;
            return AssetRuntimeState{"Test asset"};
        };
        entry.rename = [](TestHandle, std::string)
        {
            return true;
        };
        entry.retain = [this](TestHandle h)
        {
            if (!available || h != handle)
                return false;
            ++owners;
            return true;
        };
        entry.release = [this](TestHandle h)
        {
            require(h == handle && owners > 0, "Invalid release");
            --owners;
        };
        entry.dependencies = [](const nlohmann::json&)
        {
            return std::vector<PersistentAssetId>{};
        };
        entry.capture = [](TestHandle, const PersistentAssetDesc*, bool, const AssetSerializationContext&)
        {
            return nlohmann::json::object();
        };
        entry.restore = [this](const PersistentAssetDesc&, const PersistentAssetRegistry&)
        {
            handle = {19, 3};
            available = true;
            return handle;
        };
        entry.finalize = [](TestHandle, const PersistentAssetDesc&) {};
        entry.reset = [](TestHandle) {};
        entry.destroy = [this](TestHandle)
        {
            available = false;
        };
        registry.register_serializer<TestHandle>("test_asset", std::move(entry));
    }
};

struct World
{
    EventSystem events;
    EntitySystem entities{events};
    HierarchySystem hierarchy{events, entities};
    ComponentSystem components{events, entities};
    ComponentSerializationRegistry component_serializers;
    TestAssets assets;
    AssetSerializationRegistry serializers;
    PrefabSystem prefabs{entities, components, hierarchy, component_serializers, serializers};

    World()
    {
        assets.register_serializer(serializers);
        register_prefab_asset_serializer(serializers, prefabs);
        component_serializers.register_component<Link>(
            "test.link", 1,
            [](const Link& value, const ComponentSerializationContext& context)
            {
                return nlohmann::json{{"target", context.serialize_entity(value.target)},
                                      {"asset", context.serialize_asset(value.asset)},
                                      {"value", value.value}};
            },
            [](const nlohmann::json& data, const ComponentSerializationContext& context)
            {
                return Link{context.deserialize_entity(data.at("target")),
                            context.deserialize_asset<TestHandle>(data.at("asset")), data.at("value").get<int>()};
            });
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

void verify_instance(World& world, const EntityHierarchyInstance& instance, Entity parent = {})
{
    require(instance.roots.size() == 1 && instance.entities.size() == 2, "Incorrect instance hierarchy");
    const Entity root = instance.roots.front();
    const auto* link = world.components.get<Link>(root);
    require(link && link->value == 42 && link->asset == world.assets.handle, "Incorrect root component");
    require(instance.entities.contains(link->target), "Entity reference was not remapped");
    require(world.hierarchy.get_parent(link->target) == root, "Child hierarchy was not restored");
    require(world.hierarchy.get_parent(root) == parent, "Instance parent was not restored");
    const auto* child = world.components.get<Link>(link->target);
    require(child && child->target == root && child->asset == world.assets.handle,
            "Reverse reference was not remapped");
}

void test_prefab_roundtrip()
{
    TemporaryDirectory directory;
    PersistentAssetId prefab_id;
    {
        World world;
        const Entity parent = world.entities.create_entity();
        const Entity root = world.entities.create_entity();
        const Entity child = world.entities.create_entity();
        world.hierarchy.set_parent(root, parent);
        world.hierarchy.set_parent(child, root);
        world.components.add(root, Link{child, world.assets.handle, 42});
        world.components.add(child, Link{root, world.assets.handle, 7});
        world.update();

        const auto prefab = world.prefabs.capture(root, "Example");
        require(world.prefabs.get(prefab)->references.size() == 1 && world.assets.owners == 1,
                "Prefab did not own distinct dependencies");
        const auto first = world.prefabs.instantiate(prefab, parent);
        const auto second = world.prefabs.instantiate(prefab);
        require(!world.prefabs.destroy(prefab), "Destroyed prefab during deferred instantiation");
        world.update();
        verify_instance(world, first, parent);
        verify_instance(world, second);
        require(first.roots.front() != second.roots.front() && first.roots.front() != root,
                "Instances reused runtime entities");

        ProjectAssetSystem project(world.serializers);
        project.open(directory.path());
        prefab_id = project.persist(ErasedHandle::from(prefab));
        require(project.registry().entries().size() == 2, "Prefab dependencies were not persisted");
        require(!project.has_changes(), "Saved prefab was dirty");
        require(world.prefabs.rename(prefab, "Renamed") && project.has_changes(), "Rename was not tracked");
        project.save();
        require(!project.has_changes(), "Saved rename remained dirty");
        require(!world.prefabs.destroy(prefab), "Destroyed project-owned prefab");
    }
    {
        World world;
        ProjectAssetSystem project(world.serializers);
        project.open(directory.path());
        const auto prefab = project.registry().resolve<PrefabHandle>(prefab_id);
        require(world.prefabs.get(prefab)->name == "Renamed", "Prefab name did not roundtrip");
        require(world.assets.handle == TestHandle{19, 3}, "Test dependency did not get a fresh runtime handle");
        const auto instance = world.prefabs.instantiate(prefab);
        world.update();
        verify_instance(world, instance);
    }
}

void test_rejection_and_lifetime()
{
    World world;
    const auto root_id = generate_uuid();
    const auto ref_id = generate_uuid();
    PrefabAsset asset{.name = "Test"};
    asset.hierarchy.entities.push_back({root_id, std::nullopt, {}});
    asset.references.emplace(ref_id, ErasedHandle::from(world.assets.handle));

    auto invalid = asset;
    invalid.hierarchy.entities.push_back({generate_uuid(), std::nullopt, {}});
    reject([&] { world.prefabs.create(invalid); });
    require(world.assets.owners == 0, "Invalid hierarchy retained dependencies");

    invalid = asset;
    invalid.references.emplace(generate_uuid(), ErasedHandle::from(TestHandle{99, 1}));
    reject([&] { world.prefabs.create(invalid); });
    require(world.assets.owners == 0, "Failed dependency acquisition leaked ownership");

    auto prefab = world.prefabs.create(asset);
    require(world.prefabs.destroy(prefab) && world.assets.owners == 0, "Prefab destruction leaked ownership");
    auto replacement = world.prefabs.create(asset);
    require(replacement.index == prefab.index && replacement != prefab && !world.prefabs.is_valid(prefab),
            "Stale prefab handle remained valid");
    size_t enumerated = 0;
    world.prefabs.for_each(
        [&](PrefabHandle handle, const PrefabAsset& stored)
        {
            require(handle == replacement && &stored == world.prefabs.get(replacement),
                    "Prefab iteration returned a stale handle or record");
            ++enumerated;
        });
    require(enumerated == 1, "Prefab iteration did not return exactly one live record");
    require(world.prefabs.destroy(replacement), "Could not destroy replacement");

    asset.hierarchy.entities[0].components["test.link"] = {
        1, {{"target", generate_uuid()}, {"asset", ref_id}, {"value", 42}}};
    prefab = world.prefabs.create(asset);
    const Entity unrelated = world.entities.create_entity();
    world.update();
    reject([&] { world.prefabs.instantiate(prefab); });
    world.update();
    require(world.entities.entity_count() == 1 && world.entities.is_alive(unrelated),
            "Invalid instance modified existing ECS");
    require(world.prefabs.destroy(prefab) && world.assets.owners == 0, "Failed instance leaked ownership");

    const Entity root = world.entities.create_entity();
    world.components.add(root, Link{unrelated, world.assets.handle, 1});
    world.update();
    reject([&] { world.prefabs.capture(root, "External reference"); });
    require(world.assets.owners == 0, "Invalid subtree capture leaked ownership");
}

} // namespace

int main()
{
    try
    {
        test_prefab_roundtrip();
        test_rejection_and_lifetime();
        std::cout << "Prefab tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
