#include <omega/core/event/event_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_event.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{

using namespace omega;

struct Value
{
    int data;
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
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

void test_structural_changes()
{
    World world;
    const Entity root = world.entities.create_entity();
    const Entity child = world.entities.create_entity();
    const Entity leaf = world.entities.create_entity();

    require(world.components.add(child, Value{42}), "Component request rejected");
    const auto request = world.hierarchy.set_parent(child, root);
    require(request.accepted && request.request_id != 0, "Parent request rejected");
    require(world.hierarchy.set_parent(leaf, child).accepted, "Leaf request rejected");
    require(!world.hierarchy.set_parent(root, leaf), "Pending hierarchy cycle accepted");
    require(!world.hierarchy.has_parent(child), "Hierarchy changed before update");
    require(!world.components.has<Value>(child), "Component committed before update");

    world.update();

    require(world.entities.is_alive(child), "Entity not activated");
    require(world.components.get<Value>(child)->data == 42, "Component not committed");
    require(world.hierarchy.get_parent(child) == root, "Parent not committed");
    require(world.hierarchy.get_children(child).size() == 1, "Child list not committed");
    const auto& changes = world.events.get_queue<HierarchyModifiedEvent>().get_events();
    require(changes.size() == 2 && changes.front().request_id == request.request_id,
            "Committed event does not match request");

    const auto duplicate = world.hierarchy.set_parent(child, root);
    require(duplicate.accepted && duplicate.request_id == 0, "Duplicate request was queued");
    require(world.entities.destroy_entity(child), "Entity destruction rejected");
    world.update();

    require(!world.entities.is_alive(child), "Destroyed entity still alive");
    require(!world.components.has<Value>(child), "Destroyed component still present");
    require(world.hierarchy.get_parent(leaf) == root, "Surviving child not promoted");
    const auto& promotions = world.events.get_queue<HierarchyModifiedEvent>().get_events();
    require(promotions.size() == 1 && promotions.front().request_id == 0, "Promotion event is not automatic");

    const Entity replacement = world.entities.create_entity();
    require(replacement.index == child.index && replacement != child, "Entity generation was not advanced");
    world.update();
    require(world.entities.destroy_hierarchy(root, world.hierarchy), "Subtree destruction rejected");
    world.update();
    require(!world.entities.is_alive(root) && !world.entities.is_alive(leaf), "Subtree survived destruction");
    require(world.entities.is_alive(replacement), "Unrelated entity was destroyed");
}

} // namespace

int main()
{
    try
    {
        test_structural_changes();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
