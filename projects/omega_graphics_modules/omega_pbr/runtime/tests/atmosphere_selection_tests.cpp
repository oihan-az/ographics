#include <omega_pbr/features/environment/atmosphere_selection.hpp>
#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_pbr/lighting/directional_light.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega/core/event/event_system.hpp>

#include <exception>
#include <iostream>
#include <stdexcept>

namespace
{

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void test_atmosphere_selection()
{
    omega::EventSystem events;
    omega::EntitySystem entities(events);
    omega::ComponentSystem components(events, entities);

    const auto commit = [&]()
    {
        events.swap_all_buffers();
        entities.update();
        components.update();
    };

    const auto select = [&](omega::Entity current = {})
    {
        return omega::select_atmosphere(entities, components, current);
    };

    require(!select().is_valid(), "Empty world selected an atmosphere");

    const auto first = entities.create_entity();
    const auto second = entities.create_entity();
    const auto light = entities.create_entity();
    require(components.add(second, omega::Atmosphere{}), "Could not add second atmosphere");
    require(components.add(first, omega::Atmosphere{}), "Could not add first atmosphere");
    require(components.add(light, omega::DirectionalLight{}), "Could not add light");

    require(!select().is_valid(), "Pending atmosphere was selected");
    commit();

    require(select() == first, "Fallback must use the lowest entity index");
    require(select(second) == second, "Valid active atmosphere was replaced");
    require(select(light) == first, "Directional light without atmosphere was selected");

    require(components.remove<omega::Atmosphere>(first), "Could not remove atmosphere");
    commit();
    require(select(first) == second, "Removed atmosphere was retained");

    require(components.add(first, omega::Atmosphere{}), "Could not restore atmosphere");
    commit();
    require(select(second) == second, "Restored lower-index atmosphere displaced current atmosphere");
    require(entities.destroy_entity(second), "Could not destroy active atmosphere");
    require(select(second) == first, "Pending destruction was not rejected");
    commit();
    require(select(second) == first, "Destroyed atmosphere was retained");

    const auto replacement = entities.create_entity();
    require(replacement.index == second.index && replacement != second, "Entity slot was not recycled");
    require(components.add(replacement, omega::Atmosphere{}), "Could not add replacement atmosphere");
    commit();
    require(select(second) == first, "Stale generation selected a recycled entity");
    require(select(replacement) == replacement, "Replacement atmosphere was not selected");

    require(components.remove<omega::DirectionalLight>(first), "Could not remove directional light");
    commit();
    require(select(first) == replacement, "Atmosphere without directional light was retained");

    require(entities.destroy_entity(replacement), "Could not destroy replacement atmosphere");
    commit();
    require(!select(replacement).is_valid(), "No-atmosphere fallback was not selected");
}

} // namespace

int main()
{
    try
    {
        test_atmosphere_selection();
        std::cout << "Atmosphere selection tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
