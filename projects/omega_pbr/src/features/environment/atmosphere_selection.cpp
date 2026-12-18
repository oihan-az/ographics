#include <omega_pbr/features/environment/atmosphere_selection.hpp>

#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_pbr/lighting/directional_light.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>

namespace omega
{

Entity select_atmosphere(const EntitySystem& entities, const ComponentSystem& components, Entity current)
{
    const auto valid = [&](Entity entity)
    {
        return entities.is_alive(entity) && components.has<Atmosphere>(entity) &&
               components.has<DirectionalLight>(entity);
    };

    if (valid(current))
        return current;

    Entity selected{};
    for (const Entity entity : components.entities_with<Atmosphere>())
    {
        if (valid(entity) && (!selected.is_valid() || entity.index < selected.index))
            selected = entity;
    }

    return selected;
}

} // namespace omega
