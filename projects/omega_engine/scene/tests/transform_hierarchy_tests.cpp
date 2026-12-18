#include <omega/core/event/event_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace
{

using namespace omega;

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
    TransformSystem transforms{events, components, hierarchy, entities};

    Entity create(float x)
    {
        const Entity entity = entities.create_entity();
        components.add(entity, Transform{.position = Vector3{x, 0.0f, 0.0f}});
        return entity;
    }

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        transforms.prepare_hierarchy_changes();
        hierarchy.update();
        components.update();
        transforms.update();
    }

    void require_world(Entity entity, float x)
    {
        require(std::abs(transforms.get_world_matrix(entity)[3].x - x) < 0.001f, "Unexpected world position");
    }

    void require_local(Entity entity, float x)
    {
        require(std::abs(components.get<Transform>(entity)->position.x - x) < 0.001f, "Unexpected local position");
    }
};

void test_spatial_hierarchy()
{
    World world;
    const Entity parent = world.create(10.0f);
    const Entity other = world.create(20.0f);
    const Entity child = world.create(2.0f);

    require(world.hierarchy.set_parent(child, parent).accepted, "Structural parent request rejected");
    world.update();
    world.require_local(child, 2.0f);
    world.require_world(child, 12.0f);

    require(world.transforms.set_parent_keep_world(child, other), "Spatial parent request rejected");
    world.update();
    world.require_local(child, -8.0f);
    world.require_world(child, 12.0f);

    require(world.transforms.clear_parent_keep_world(child), "Spatial detach rejected");
    world.update();
    world.require_local(child, 12.0f);
    world.require_world(child, 12.0f);

    require(world.hierarchy.set_parent(child, parent).accepted, "Structural request rejected");
    require(world.transforms.set_parent_keep_world(child, other), "Second spatial request rejected");
    world.update();
    world.require_local(child, -8.0f);
    world.require_world(child, 12.0f);

    require(world.transforms.set_parent_keep_world(child, parent), "Spatial request rejected");
    require(world.hierarchy.clear_parent(child).accepted, "Structural detach rejected");
    world.update();
    world.require_local(child, -8.0f);
    world.require_world(child, -8.0f);

    require(world.hierarchy.set_parent(child, parent).accepted, "Structural parent request rejected");
    world.update();
    world.require_world(child, 2.0f);
    require(world.entities.destroy_entity(parent), "Parent destruction rejected");
    world.update();
    world.require_local(child, 2.0f);
    world.require_world(child, 2.0f);
}

} // namespace

int main()
{
    try
    {
        test_spatial_hierarchy();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
