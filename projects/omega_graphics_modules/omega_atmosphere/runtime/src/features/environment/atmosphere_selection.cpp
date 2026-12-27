#include <omega_atmosphere/features/environment/atmosphere_selection.hpp>

#include <omega_scene/scene/scene.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>

namespace omega
{

Entity resolve_atmosphere_sun(const EntitySystem& entities, const ComponentSystem& components, const Scene* scene,
                              std::string_view sun_id)
{
    Entity selected{};
    for (const Entity entity : components.entities_with<DirectionalLight>())
    {
        if (!entities.is_alive(entity))
            continue;
        if (scene)
        {
            const auto it = scene->entities().find(entity);
            if (it == scene->entities().end())
                continue;
            if (!sun_id.empty() && it->second == sun_id)
                return entity;
        }
        if (sun_id.empty() && (!selected.is_valid() || entity.index < selected.index))
            selected = entity;
    }
    return selected;
}

} // namespace omega
