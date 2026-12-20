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

    auto parent = world.entities.create_entity();
    auto child = world.entities.create_entity();
    world.components.add(parent, Name{"Root"});
    world.components.add(child, Transform{.position = {2.0f, 4.0f, 6.0f}});
    require(static_cast<bool>(world.hierarchy.set_parent(child, parent)), "Could not parent child");
    world.update();

    require(document.is_dirty(), "New document should be unsaved");
    const auto saved = document.capture({});
    require(saved.entities.size() == 2, "Transient editor camera was captured");
    const auto root_id = document.scene().entities().at(parent);
    const auto child_id = document.scene().entities().at(child);
    SceneSerializer::save(project.resolve_scene_path(relative), saved);
    document.mark_saved(relative);
    projects.set_startup_scene(relative);
    projects.save();

    require(!document.is_dirty(), "Saved document should be clean");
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
    require(!document.is_dirty(), "Undo to the saved state should clear dirty state");

    const auto resolve_entities = [&]
    {
        for (const auto& [entity, id] : document.scene().entities())
        {
            if (id == root_id)
                parent = entity;
            if (id == child_id)
                child = entity;
        }
    };
    require(!document.reparent(world.transforms, parent, child), "Cycle should be rejected");
    require(document.reparent(world.transforms, child, std::nullopt), "Could not detach child");
    world.update();
    document.complete_scene_action();
    require(!world.hierarchy.has_parent(child), "Detach was not applied");
    require(document.undo(), "Could not undo reparenting");
    world.update();
    document.complete_scene_action();
    resolve_entities();
    require(world.hierarchy.get_parent(child) == parent, "Undo should restore the parent");
    require(document.redo(), "Could not redo reparenting");
    world.update();
    document.complete_scene_action();
    resolve_entities();
    require(!world.hierarchy.has_parent(child), "Redo should detach the child again");
    require(document.undo(), "Could not restore the saved hierarchy");
    world.update();
    document.complete_scene_action();
    resolve_entities();
    require(!document.is_dirty(), "Restored hierarchy and name should match the saved state");

    auto draft = *world.components.get<Transform>(child);
    using TransformSource = SceneDocument::TransformSource;
    draft.position.x = 3.0f;
    document.preview_transform(child, draft, TransformSource::Inspector, true);
    document.end_transform_frame();
    draft.position.x = 4.0f;
    document.preview_transform(child, draft, TransformSource::Inspector, true);
    document.end_transform_frame();
    document.preview_transform(child, draft, TransformSource::Inspector, false);
    document.undo();
    require(world.components.get<Transform>(child)->position.x == 2.0f, "Undo should restore the start of the drag");
    document.redo();
    require(world.components.get<Transform>(child)->position.x == 4.0f, "Redo should restore the end of the drag");

    draft.position.x = 8.0f;
    document.preview_transform(child, draft, TransformSource::Gizmo, true);
    require(document.cancel_transform(), "Active gizmo edit should cancel");
    document.preview_transform(child, draft, TransformSource::Gizmo, true);
    document.preview_transform(child, draft, TransformSource::Gizmo, false);
    require(world.components.get<Transform>(child)->position.x == 4.0f, "Cancelled gizmo must stay reverted");
    document.undo();
    require(!document.is_dirty(), "Undo after cancellation should return to the saved scene");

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
    document.mark_saved(relative);
    require(!document.is_dirty(), "Loaded document should be clean");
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
    require(document.is_dirty(), "New untitled scene must be unsaved");

    projects.close();
    const auto moved = root.path() / "Moved";
    std::filesystem::rename(manifest.parent_path(), moved);
    const auto& relocated = projects.open(moved / manifest.filename());
    require(SceneSerializer::load(relocated.resolve_scene_path(relative)) == saved, "Relocated scene changed");
}

void test_structural_history()
{
    World world;
    ComponentSerializationRegistry serializers;
    register_component_serializers(serializers);
    SceneDocument document(world.entities, world.components, world.hierarchy, serializers);
    document.mark_saved("scene");

    Entity entity;
    require(document.record_scene_action("Create Entity",
                                         [&]
                                         {
                                             entity = world.entities.create_entity();
                                             return entity.is_valid();
                                         }),
            "Could not record creation");
    world.update();
    document.complete_scene_action();
    require(document.is_dirty(), "Creation must change the revision");
    require(document.rename(entity, "Renamed"), "Could not rename the new entity");
    world.update();
    require(document.record_scene_action("Delete Entity", [&] { return world.entities.destroy_entity(entity); }),
            "Could not record deletion");
    world.update();
    document.complete_scene_action();
    const auto position_before_request = document.history_position();
    document.request_history(false);
    require(document.history_position() == position_before_request, "Request should not replay during drawing");
    document.replay_requested_history();
    require(document.history_position() + 1 == position_before_request,
            "Replay should advance undo at the frame boundary");
    world.update();
    document.complete_scene_action();
    const auto restored = document.scene().entities().begin()->first;
    const auto* restored_name = world.components.get<Name>(restored);
    require(restored_name && restored_name->value == "Renamed", "Undo must restore the entity and its name");
    require(document.undo(), "Rename history must resolve the recreated entity");
    world.update();
    require(!world.components.has_requested<Name>(restored), "Undo should remove the name");
    require(document.undo(), "Could not undo creation");
    world.update();
    document.complete_scene_action();
    require(!document.is_dirty(), "Undo to the saved revision must clear dirty state");

    require(document.redo(), "Could not redo creation");
    world.update();
    document.complete_scene_action();
    document.mark_saved("scene");
    require(document.undo(), "Could not return to the start");
    world.update();
    document.complete_scene_action();
    require(document.record_scene_action("Create Entity on New Branch",
                                         [&] { return world.entities.create_entity().is_valid(); }),
            "Could not apply a new edit after undo");
    world.update();
    document.complete_scene_action();
    require(document.is_dirty(), "An edit at the saved depth must have a distinct revision");
    require(!document.saved_history_position(), "The saved revision is no longer reachable");

    document.mark_saved("scene");
    document.note_untracked_edit();
    require(document.is_dirty(), "Untracked inspector edits must mark the scene dirty");
}

void test_property_gestures_and_scopes()
{
    World world;
    ComponentSerializationRegistry serializers;
    SceneDocument document(world.entities, world.components, world.hierarchy, serializers);
    document.mark_saved("scene");
    using Icon = SceneDocument::HistoryIcon;
    using Scope = SceneDocument::HistoryScope;

    int value = 0;
    const auto change = [&](int next, Scope scope, uint32_t gesture)
    {
        const auto before = value;
        value = next;
        require(document.record_applied_edit(
                    "Property",
                    [&, before, next](bool forward)
                    {
                        value = forward ? next : before;
                        return true;
                    },
                    Icon::Component, scope, gesture),
                "Could not record property edit");
    };

    change(1, Scope::Scene, 42);
    document.end_history_frame(42);
    change(2, Scope::Scene, 42);
    document.end_history_frame(0);
    require(document.history_size() == 1, "One active control must produce one history entry");
    require(document.undo() && value == 0, "Undo must restore the start of the drag");
    require(document.redo() && value == 2, "Redo must restore the end of the drag");

    document.mark_saved("scene");
    change(3, Scope::Scene, 42);
    document.end_history_frame(0);
    require(document.history_size() == 2, "A new gesture on the same control needs a new entry");
    require(document.undo() && !document.is_dirty(), "Undo should return to the saved scene revision");
    change(4, Scope::Asset, 0);
    require(!document.is_dirty(), "Asset edits must leave the scene revision alone");
    change(5, Scope::Pipeline, 0);
    require(!document.is_dirty(), "Pipeline edits must leave the scene revision alone");
    document.forget_pipeline_history();
    require(document.history_size() == 2 && document.undo() && value == 2,
            "Dropping stale feature entries should leave asset history usable");
}

} // namespace

int main()
{
    try
    {
        test_scene_document();
        test_structural_history();
        test_property_gestures_and_scopes();
        std::cout << "Editor scene document tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
