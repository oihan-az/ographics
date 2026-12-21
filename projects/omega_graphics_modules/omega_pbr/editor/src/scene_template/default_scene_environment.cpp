#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>

#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_pbr/lighting/directional_light.hpp>
#include <omega_pbr/atmosphere/atmosphere.hpp>
#include <omega_pbr/shadows/directional_shadow.hpp>

namespace omega_editor
{

omega::Entity create_default_scene_environment(omega::EntitySystem& entities, omega::ComponentSystem& components)
{
    const auto entity = entities.create_entity();

    omega::Transform transform;
    transform.rotation = omega::Quaternion{0.70710678f, -0.70710678f, 0.0f, 0.0f};
    components.add(entity, transform);

    omega::DirectionalLight light;
    light.color = {0.9f, 0.85f, 0.8f};
    light.intensity = 2.0f;
    components.add(entity, light);

    components.add(entity, omega::Atmosphere{});
    components.add(entity, omega::DirectionalShadow{});
    return entity;
}

} // namespace omega_editor
