#include <omega_editor/scene/scene_document.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/name.hpp>
#include <omega_project/project_system.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{

using namespace omega;
using omega_editor::SceneDocument;

struct World
{
    EventSystem events;
    EntitySystem entities{events};
    HierarchySystem hierarchy{events, entities};
    ComponentSystem components{events, entities};
    TransformSystem transforms{events, components, hierarchy, entities};

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        transforms.prepare_hierarchy_changes();
        hierarchy.update();
        components.update();
        transforms.update();
    }
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename F> void require_rejected(F action)
{
    try
    {
        action();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected operation to be rejected");
}

void test_scene_document()
{
    TemporaryDirectory root;
    ProjectSystem projects;
    const auto& project = projects.create({.name = "Scene Project", .location = root.path()});
    const std::filesystem::path relative = "Scenes/Main.scene";

    require_rejected([&] { project.resolve_scene_path("../outside.scene"); });
    require_rejected([&] { project.resolve_scene_path("Scenes/../outside.scene"); });

    ComponentSerializationRegistry serializers;
    register_component_serializers(serializers);

    World world;
    SceneDocument document(world.entities, world.components, world.hierarchy, serializers);
    const auto camera = world.entities.create_entity();
    document.exclude(camera);
    world.components.add(camera, Name{"Editor Camera"});

    const auto parent = world.entities.create_entity();
    const auto child = world.entities.create_entity();
    world.components.add(parent, Name{"Root"});
    world.components.add(child, Transform{.position = {2.0f, 4.0f, 6.0f}});
    require(static_cast<bool>(world.hierarchy.set_parent(child, parent)), "Could not parent child");
    world.update();

    require(document.has_changes({}), "New document should be unsaved");
    const auto saved = document.capture({});
    require(saved.entities.size() == 2, "Transient editor camera was captured");
    const auto root_id = document.scene().entities().at(parent);
    const auto child_id = document.scene().entities().at(child);
    SceneSerializer::save(project.resolve_scene_path(relative), saved);
    document.mark_saved(relative, saved);
    projects.set_startup_scene(relative);
    projects.save();

    require(!document.has_changes({}), "Saved document should be clean");
    world.components.get<Transform>(child)->position.x = 9.0f;
    require(document.has_changes({}), "Component edit not detected");
    world.components.get<Transform>(child)->position.x = 2.0f;
    require(!document.has_changes({}), "Reverted edit should be clean");

    require(document.rename(child, "Child"), "Could not name unnamed child");
    world.update();
    document.undo();
    world.update();
    require(!world.components.has_requested<Name>(child), "Undo should remove the added name");
    document.redo();
    world.update();
    require(world.components.get<Name>(child)->value == "Child", "Redo should restore the name");
    document.undo();
    world.update();
    require(!document.has_changes({}), "Undo to the saved state should clear dirty state");

    require(!document.reparent(world.transforms, parent, child), "Cycle should be rejected");
    require(document.reparent(world.transforms, child, std::nullopt), "Could not detach child");
    world.update();
    require(!world.hierarchy.has_parent(child), "Detach was not applied");
    document.undo();
    world.update();
    require(world.hierarchy.get_parent(child) == parent, "Undo should restore the parent");
    document.redo();
    world.update();
    require(!world.hierarchy.has_parent(child), "Redo should detach the child again");
    document.undo();
    world.update();
    require(!document.has_changes({}), "Restored hierarchy and name should match the saved state");

    const auto new_entity = world.entities.create_entity();
    world.update();
    require(document.has_changes({}), "New entity not detected");
    world.entities.destroy_entity(new_entity);
    world.update();
    require(!document.has_changes({}), "Deleted temporary entity should be gone");

    auto bad = saved;
    bad.entities.front().components.emplace("omega.unknown", SerializedComponent{});
    require_rejected([&] { document.replace(bad, {}); });
    world.update();
    require(world.entities.is_alive(parent) && world.entities.is_alive(child), "Failed open destroyed the old scene");

    // Reopen the project and resolve its startup scene relative to its own root
    const auto manifest = project.manifest_path();
    projects.close();
    const auto& reopened = projects.open(manifest);
    require(reopened.desc().startup_scene == relative, "Startup scene was not restored");
    const auto loaded = SceneSerializer::load(reopened.resolve_scene_path(*reopened.desc().startup_scene));

    document.replace(loaded, {});
    world.update();
    document.mark_saved(relative, document.capture({}));
    require(!document.has_changes({}), "Loaded document should be clean");
    require(world.entities.is_alive(camera), "Scene replacement destroyed the editor camera");
    require(!world.entities.is_alive(parent) && !world.entities.is_alive(child), "Old scene entities are still alive");

    Entity restored_parent;
    Entity restored_child;
    for (const auto& [entity, id] : document.scene().entities())
    {
        if (id == root_id)
            restored_parent = entity;
        if (id == child_id)
            restored_child = entity;
    }
    require(world.entities.is_alive(restored_parent) && world.entities.is_alive(restored_child),
            "Persistent scene identities were not restored");
    require(world.hierarchy.get_parent(restored_child) == restored_parent, "Restored hierarchy changed");

    document.replace({}, {});
    world.update();
    require(document.capture({}).entities.empty() && !document.path(), "New scene is not empty");
    require(world.entities.is_alive(camera), "New scene destroyed the editor camera");
    require(document.has_changes({}), "New untitled scene must be unsaved");

    projects.close();
    const auto moved = root.path() / "Moved";
    std::filesystem::rename(manifest.parent_path(), moved);
    const auto& relocated = projects.open(moved / manifest.filename());
    require(SceneSerializer::load(relocated.resolve_scene_path(relative)) == saved, "Relocated scene changed");
}

} // namespace

int main()
{
    try
    {
        test_scene_document();
        std::cout << "Editor scene document tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
