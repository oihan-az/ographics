#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/name.hpp>
#include <omega/core/uuid.hpp>

#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_graphics/camera/camera.hpp>
#include <omega_pbr/lighting/point_light.hpp>
#include <omega_pbr/lighting/spot_light.hpp>
#include <omega_pbr/shadows/directional_shadow.hpp>
#include <omega_pbr/shadows/point_shadow.hpp>
#include <omega_pbr/shadows/spot_shadow.hpp>
#include <omega_scene/transform/transform.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace omega
{

struct TestBase
{
};

struct TestProvider : TestBase
{
    uint32_t value = 0;
};

struct TestDependent
{
    uint32_t value = 0;
};

template <> struct ComponentBases<TestProvider>
{
    using Types = TypeList<TestBase>;
};

template <> struct ComponentTraits<TestDependent>
{
    using Dependencies = TypeList<AnyDerived<TestBase>, Transform>;
};

} // namespace omega

namespace
{

using namespace omega;

struct TestWorld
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

struct UnsupportedComponent
{
    float value = 0.0f;
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename F> void require_rejected(F action, std::string_view message)
{
    try
    {
        action();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error(std::string(message));
}

void register_test_serializers(ComponentSerializationRegistry& registry)
{
    registry.register_component<TestDependent>(
        "test.dependent", 1, [](const TestDependent& component) { return nlohmann::json{{"value", component.value}}; },
        [](const nlohmann::json& data) { return TestDependent{json_uint32(data.at("value"))}; });
    registry.register_component<TestProvider>(
        "test.provider", 1, [](const TestProvider& component) { return nlohmann::json{{"value", component.value}}; },
        [](const nlohmann::json& data)
        {
            TestProvider result;
            result.value = json_uint32(data.at("value"));
            return result;
        });
}

Entity find_entity(const Scene& scene, const std::string& id)
{
    for (const auto& [entity, uuid] : scene.entities())
    {
        if (uuid == id)
            return entity;
    }
    throw std::runtime_error("Scene entity missing");
}

void test_scene_round_trip()
{
    ComponentSerializationRegistry registry;
    register_component_serializers(registry);
    register_pbr_component_serializers(registry);
    register_test_serializers(registry);

    TestWorld source;
    Scene scene;
    const auto parent = source.entities.create_entity();
    const auto child = source.entities.create_entity();
    const auto sibling = source.entities.create_entity();
    const auto empty = source.entities.create_entity();
    const auto editor_camera = source.entities.create_entity();

    const std::string parent_id = scene.track(parent);
    const std::string child_id = scene.track(child);
    const std::string sibling_id = scene.track(sibling);
    const std::string empty_id = scene.track(empty);
    require(is_canonical_uuid(parent_id) && parent_id == scene.track(parent), "Scene identity changed");

    auto& components = source.components;
    require(components.add(parent, Name{"Scene root"}), "Could not add name");
    require(components.add(parent, Transform{.position = {2.0f, 4.0f, 8.0f}}), "Could not add transform");

    DirectionalShadow shadow;
    shadow.map.resolution = 4096;
    shadow.filter.mode = ShadowFilterMode::PCSS;
    shadow.filter.filter_samples = 32;
    shadow.cascades.count = 3;
    shadow.cascades.split_mode = CascadeSplitMode::Manual;
    shadow.cascades.manual_splits = {10.0f, 30.0f};
    require(components.add(parent, DirectionalLight{{0.4f, 0.8f, 0.9f}, 2.0f}), "Could not add directional light");
    require(components.add(parent, shadow), "Could not add directional shadow");
    require(components.add(parent, Atmosphere{.ground_offset = 4.0f}), "Could not add atmosphere");

    require(components.add(child, Transform{.position = {1.0f, 2.0f, 3.0f},
                                            .rotation = {0.5f, 0.5f, 0.5f, 0.5f},
                                            .scale = {2.0f, 3.0f, 4.0f}}),
            "Could not add local transform");
    require(components.add(child, Name{"Child"}), "Could not add name");
    require(components.add(child, PerspectiveCamera{{radians(70.0f), 1.5f, 0.2f, 500.0f}}), "Could not add camera");
    require(components.add(child, PointLight{{1.0f, 0.3f, 0.1f}, 4.0f, 8.0f}), "Could not add point light");
    require(components.add(child, PointShadow{.near_plane = 0.3f}), "Could not add point shadow");

    TestProvider provider;
    provider.value = 42;
    require(components.add(child, provider), "Could not add alternative provider");
    require(components.add(child, TestDependent{123}), "Could not add dependent");

    require(components.add(sibling, OrthogonalCamera{{-8.0f, 9.0f, -2.0f, 4.0f, 0.5f, 50.0f}}),
            "Could not add orthogonal camera");
    require(components.add(sibling, SpotLight{Vector3{1.0f}, 4.0f, 12.0f, radians(10.0f), radians(25.0f)}),
            "Could not add spot light");
    require(components.add(sibling, SpotShadow{.near_plane = 0.5f}), "Could not add spot shadow");

    require(components.add(editor_camera, UnsupportedComponent{}), "Could not add transient component");
    require(static_cast<bool>(source.hierarchy.set_parent(sibling, parent)), "Could not set sibling");
    require(static_cast<bool>(source.hierarchy.set_parent(child, parent)), "Could not set child");

    source.update();

    const SceneDesc captured = SceneSerializer::capture(scene, source.entities, components, source.hierarchy, registry);
    require(captured.entities.size() == 4, "Scene capture leaked editor-only entities or dropped empty entities");
    require(captured.entities[0].id == parent_id && captured.entities[1].id == sibling_id &&
                captured.entities[2].id == child_id && captured.entities[3].id == empty_id,
            "Scene capture did not preserve hierarchy order");

    const TemporaryDirectory directory;
    const auto first = directory.path() / "Main.scene";
    const auto second = directory.path() / "RoundTrip.scene";
    SceneSerializer::save(first, captured);
    const auto loaded = SceneSerializer::load(first);

    TestWorld target;
    // Force different runtime handles
    const auto unrelated = target.entities.create_entity();
    target.components.add(unrelated, Name{"Not part of loaded scene"});
    target.update();

    const Scene restored =
        SceneSerializer::instantiate(loaded, target.entities, target.components, target.hierarchy, registry);
    target.update();

    const auto new_parent = find_entity(restored, parent_id);
    const auto new_child = find_entity(restored, child_id);
    const auto new_sibling = find_entity(restored, sibling_id);
    require(new_parent != parent && new_child != child && target.entities.is_alive(unrelated),
            "Scene load reused source handles or modified unrelated entities");
    require(target.hierarchy.get_children(new_parent) == std::vector<Entity>{new_sibling, new_child},
            "Scene load did not restore child order");
    require(target.components.get<Transform>(new_child)->position == Vector3(1.0f, 2.0f, 3.0f),
            "Scene load did not preserve the local transform");
    require(target.components.get<TestDependent>(new_child)->value == 123 &&
                target.components.get<TestProvider>(new_child)->value == 42,
            "Generic serializer or alternative dependency was not restored");
    require(target.components.get<DirectionalShadow>(new_parent)->cascades.manual_splits ==
                std::vector<float>{10.0f, 30.0f},
            "Directional shadow properties were not restored");

    const auto recaptured =
        SceneSerializer::capture(restored, target.entities, target.components, target.hierarchy, registry);
    SceneSerializer::save(second, recaptured);
    require(read_text_file(first, 1024 * 1024) == read_text_file(second, 1024 * 1024),
            "Scene capture/load/save changed serialized values or identity");

    // Validation errors must not overwrite an existing valid scene
    auto broken = loaded;
    broken.entities[1].parent = generate_uuid();
    require_rejected([&] { SceneSerializer::save(first, broken); }, "Missing parent was accepted");
    require(read_text_file(first, 1024 * 1024) == read_text_file(second, 1024 * 1024),
            "Invalid save replaced the previous scene");
}

void test_invalid_scenes()
{
    ComponentSerializationRegistry registry;
    register_component_serializers(registry);
    register_pbr_component_serializers(registry);
    register_test_serializers(registry);

    TestWorld target;
    const auto unrelated = target.entities.create_entity();
    target.update();

    SceneDesc valid;
    valid.entities.push_back({.id = generate_uuid(), .parent = std::nullopt, .components = {}});
    valid.entities.push_back({.id = generate_uuid(), .parent = valid.entities[0].id, .components = {}});

    const auto reject = [&](SceneDesc scene)
    {
        require_rejected(
            [&]
            { SceneSerializer::instantiate(scene, target.entities, target.components, target.hierarchy, registry); },
            "Invalid scene was accepted");
        target.update();
        require(target.entities.entity_count() == 1 && target.entities.is_alive(unrelated),
                "Rejected scene modified the existing ECS");
    };

    auto broken = valid;
    broken.entities[0].parent = broken.entities[1].id;
    reject(broken);
    broken = valid;
    broken.entities[1].id = broken.entities[0].id;
    reject(broken);
    broken = valid;
    broken.entities[1].parent = generate_uuid();
    reject(broken);
    broken = valid;
    broken.entities[1].components["unknown.component"] = {};
    reject(broken);
    broken = valid;
    broken.entities[1].components["omega.name"] = {2, {{"value", "Unknown version"}}};
    reject(broken);
    broken = valid;
    broken.entities[1].components["omega.transform"] = {1, {{"position", "invalid"}}};
    reject(broken);
    broken = valid;
    broken.entities[1].components["omega.directional_light"] = {1,
                                                                {{"color", {1.0f, 1.0f, 1.0f}}, {"intensity", 1.0f}}};
    reject(broken);
    broken = valid;
    broken.entities[1].components["test.dependent"] = {1, {{"value", 8}}};
    reject(broken);
    broken = valid;
    broken.entities[1].components["omega.name"] = {1, {{"value", std::numeric_limits<double>::quiet_NaN()}}};
    reject(broken);

    require_rejected([&] { register_component_serializers(registry); }, "Duplicate registration was accepted");

    Scene scene;
    scene.track(unrelated);
    target.components.add(unrelated, UnsupportedComponent{});
    target.update();
    require_rejected(
        [&] { SceneSerializer::capture(scene, target.entities, target.components, target.hierarchy, registry); },
        "Scene capture silently dropped unsupported component");
    require(scene.untrack(unrelated), "Could not remove scene membership");
    require(SceneSerializer::capture(scene, target.entities, target.components, target.hierarchy, registry)
                .entities.empty(),
            "Scene membership removal was not honored");
}

void test_invalid_scene_files()
{
    const TemporaryDirectory directory;
    const auto path = directory.path() / "Invalid.scene";

    for (const char* contents : {
             "{invalid json",
             R"({"format_version":2,"entities":[]})",
             R"({"format_version":1,"entities":{}})",
             R"({"format_version":1,"format_version":1,"entities":[]})",
             R"({"format_version":4294967296,"entities":[]})",
         })
    {
        {
            std::ofstream output(path);
            output << contents;
        }
        require_rejected([&] { SceneSerializer::load(path); }, "Invalid scene file was accepted");
    }
}

} // namespace

int main()
{
    try
    {
        test_scene_round_trip();
        test_invalid_scenes();
        test_invalid_scene_files();
        std::cout << "Scene serialization tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Scene serialization tests failed: " << error.what() << '\n';
        return 1;
    }
}
