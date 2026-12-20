#include <omega/core/event/event_system.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/handle.hpp>
#include <omega/core/uuid.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega_serialization/asset/component_asset_references.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace structural_test
{
struct Base
{
    int value = 0;
};
struct Dependant
{
    int value = 0;
};
} // namespace structural_test

template <> struct omega::ComponentTraits<structural_test::Dependant>
{
    using Dependencies = omega::TypeList<structural_test::Base>;
};

namespace
{

using namespace omega;

struct TestAssetTag;
struct OtherAssetTag;
using TestHandle = Handle<TestAssetTag>;
using OtherHandle = Handle<OtherAssetTag>;

struct Link
{
    Entity entity;
    TestHandle asset;
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename F> void reject(F action)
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

struct World
{
    EventSystem events;
    EntitySystem entities{events};
    HierarchySystem hierarchy{events, entities};
    ComponentSystem components{events, entities};

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        hierarchy.update();
        components.update();
    }
};

void test_reference_callbacks()
{
    const TestHandle original{2, 1};
    const TestHandle restored{9, 3};
    ComponentSerializationContext context{.write_asset =
                                              [original](ErasedHandle handle)
                                          {
                                              require(handle == ErasedHandle::from(original),
                                                      "Unexpected asset handle");
                                              return "local_reference";
                                          },
                                          .read_asset =
                                              [restored](const PersistentAssetId& id)
                                          {
                                              require(id == "local_reference", "Unexpected reference ID");
                                              return ErasedHandle::from(restored);
                                          }};

    const auto encoded = context.serialize_asset(original);
    require(encoded == "local_reference", "Asset identity not encoded");
    require(context.deserialize_asset<TestHandle>(encoded) == restored, "Asset was not remapped");
    reject([&] { context.deserialize_asset<OtherHandle>(encoded); });
    reject([&] { ComponentSerializationContext{}.serialize_asset(original); });
    reject([&] { ComponentSerializationContext{}.deserialize_asset<TestHandle>(encoded); });
    require(ComponentSerializationContext{}.serialize_asset(TestHandle{}).is_null(), "Empty reference not preserved");
    require(!ComponentSerializationContext{}.deserialize_asset<TestHandle>(nullptr).is_valid(),
            "Empty reference must not require a reader");
}

void test_persistence_and_hierarchy()
{
    TemporaryDirectory directory;
    PersistentAssetRegistry first;
    first.load(directory.path());
    const auto asset_id = generate_uuid();
    const TestHandle handle{4, 1};
    first.put({asset_id, "test_asset", "Original"});
    first.bind(asset_id, ErasedHandle::from(handle), {"test_asset", typeid(TestHandle)});
    first.save();

    ComponentSerializationRegistry serializers;
    serializers.register_component<Link>(
        "test.link", 1,
        [](const Link& value, const ComponentSerializationContext& context)
        {
            return nlohmann::json{{"entity", context.serialize_entity(value.entity)},
                                  {"asset", context.serialize_asset(value.asset)}};
        },
        [](const nlohmann::json& data, const ComponentSerializationContext& context)
        {
            return Link{context.deserialize_entity(data.at("entity")),
                        context.deserialize_asset<TestHandle>(data.at("asset"))};
        });

    World source;
    const auto root = source.entities.create_entity();
    const auto child = source.entities.create_entity();
    require(source.hierarchy.set_parent(child, root).accepted, "Parent request rejected");
    require(source.components.add(root, Link{child, handle}), "Component request rejected");
    source.update();

    const EntityHierarchyEntities members{{root, generate_uuid()}, {child, generate_uuid()}};
    const auto desc = EntityHierarchySerializer::capture(members, source.entities, source.components, source.hierarchy,
                                                         serializers, make_component_serialization_context(first));
    const auto json = EntityHierarchySerializer::serialize(desc);
    require(EntityHierarchySerializer::deserialize(json) == desc, "Hierarchy JSON roundtrip failed");

    PersistentAssetRegistry second;
    second.load(directory.path());
    require(!second.find_handle(asset_id), "Runtime handles persisted across sessions");
    const TestHandle new_handle{8, 2};
    second.bind(asset_id, ErasedHandle::from(new_handle), {"test_asset", typeid(TestHandle)});

    World target;
    const auto instance =
        EntityHierarchySerializer::instantiate(desc, target.entities, target.components, target.hierarchy, serializers,
                                               make_component_serialization_context(second));
    target.update();
    require(instance.roots.size() == 1, "Hierarchy root missing");
    const auto children = target.hierarchy.get_children(instance.roots.front());
    require(children.size() == 1, "Hierarchy child missing");
    const auto* link = target.components.get<Link>(instance.roots.front());
    require(link && link->entity == children.front() && link->asset == new_handle, "References were not remapped");

    reject([&] { parse_json_document(R"({"same":1,"same":2})"); });
}

void test_hierarchy_reconcile()
{
    using namespace structural_test;
    ComponentSerializationRegistry serializers;
    serializers.register_component<Base>(
        "test.base", 1, [](const Base& value) { return nlohmann::json{{"value", value.value}}; },
        [](const nlohmann::json& data) { return Base{data.at("value").get<int>()}; });
    serializers.register_component<Dependant>(
        "test.dependant", 1, [](const Dependant& value) { return nlohmann::json{{"value", value.value}}; },
        [](const nlohmann::json& data) { return Dependant{data.at("value").get<int>()}; });
    serializers.register_component<Link>(
        "test.link", 1, [](const Link& value, const ComponentSerializationContext& context)
        { return nlohmann::json{{"entity", context.serialize_entity(value.entity)}}; },
        [](const nlohmann::json& data, const ComponentSerializationContext& context)
        { return Link{context.deserialize_entity(data.at("entity")), {}}; });

    World world;
    const auto parent = world.entities.create_entity();
    const auto child = world.entities.create_entity();
    const auto other = world.entities.create_entity();
    require(world.hierarchy.set_parent(child, parent).accepted, "Could not set up hierarchy");
    require(world.components.add(child, Base{7}) && world.components.add(child, Dependant{11}),
            "Could not set up dependent components");
    require(world.components.add(other, Link{child, {}}), "Could not set up reference");
    world.update();

    const auto parent_id = generate_uuid();
    const auto child_id = generate_uuid();
    const auto other_id = generate_uuid();
    EntityHierarchyEntities members{{parent, parent_id}, {child, child_id}, {other, other_id}};
    const auto capture = [&]
    {
        return EntityHierarchySerializer::capture(members, world.entities, world.components, world.hierarchy,
                                                  serializers);
    };
    const auto apply = [&](const EntityHierarchyDesc& desired)
    {
        members = EntityHierarchySerializer::reconcile(capture(), desired, members, world.entities, world.components,
                                                       world.hierarchy, serializers);
        world.update();
    };

    const auto original = capture();
    auto without_parent = original;
    std::erase_if(without_parent.entities, [&](const auto& record) { return record.id == parent_id; });
    for (auto& record : without_parent.entities)
    {
        if (record.id == child_id)
        {
            record.parent.reset();
            record.components.clear();
        }
    }

    apply(without_parent);
    require(world.entities.is_alive(child) && world.entities.is_alive(other), "Survivor handle changed");
    require(!world.entities.is_alive(parent) && !world.hierarchy.has_parent(child), "Parent removal failed");
    require(!world.components.has<Base>(child) && !world.components.has<Dependant>(child), "Dependent removal failed");

    apply(original);
    const auto restored_parent = world.hierarchy.get_parent(child);
    require(restored_parent != parent && members.at(restored_parent) == parent_id,
            "Undo did not recreate just the missing parent");
    require(world.components.get<Base>(child)->value == 7 && world.components.get<Dependant>(child)->value == 11,
            "Undo did not restore the dependent component values");
    require(world.components.get<Link>(other)->entity == child, "Restoration disturbed an existing reference");

    auto replacement = original;
    for (auto& record : replacement.entities)
    {
        if (record.id == other_id)
            record.components.at("test.link").data["entity"] = parent_id;
    }
    apply(replacement);
    require(world.components.get<Link>(other)->entity == restored_parent, "Reference was not rebound by identity");
    auto invalid = replacement;
    for (auto& record : invalid.entities)
    {
        if (record.id == other_id)
            record.components.at("test.link").data["entity"] = generate_uuid();
    }
    reject([&] { apply(invalid); });
    require(world.components.get<Link>(other)->entity == restored_parent, "Invalid replay altered a survivor");
}

void test_asset_serializer_registration()
{
    AssetSerializationRegistry registry;
    AssetSerializer<TestHandle> serializer;
    serializer.inspect = [](TestHandle) -> std::optional<AssetRuntimeState>
    {
        return AssetRuntimeState{"test"};
    };
    serializer.rename = [](TestHandle, std::string)
    {
        return true;
    };
    serializer.retain = [](TestHandle)
    {
        return true;
    };
    serializer.release = [](TestHandle) {};
    serializer.dependencies = [](const nlohmann::json&)
    {
        return std::vector<PersistentAssetId>{};
    };
    serializer.capture = [](TestHandle, const PersistentAssetDesc*, bool, const AssetSerializationContext&)
    {
        return nlohmann::json::object();
    };
    serializer.restore = [](const PersistentAssetDesc&, const PersistentAssetRegistry&)
    {
        return TestHandle{5, 2};
    };
    serializer.finalize = [](TestHandle, const PersistentAssetDesc&) {};
    serializer.reset = [](TestHandle) {};
    serializer.destroy = [](TestHandle) {};

    registry.register_serializer<TestHandle>("test_asset", serializer);
    const auto& entry = registry.require("test_asset");
    require(entry.handle_type == typeid(TestHandle), "Registered handle type missing");
    require(entry.restore({}, PersistentAssetRegistry{}) == ErasedHandle::from(TestHandle{5, 2}), "Restore failed");
    reject([&] { entry.inspect(ErasedHandle::from(OtherHandle{5, 2})); });
    reject([&] { registry.register_serializer<TestHandle>("duplicate", serializer); });
}

} // namespace

int main()
{
    try
    {
        test_reference_callbacks();
        test_persistence_and_hierarchy();
        test_asset_serializer_registration();
        test_hierarchy_reconcile();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
