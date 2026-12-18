#ifndef OMEGA_ENTITY_NAME_HPP
#define OMEGA_ENTITY_NAME_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_scene/name/name.hpp>

#include <string>

namespace omega
{

class ComponentSystem;

const Name* get_entity_name(Entity entity, const ComponentSystem& components);
std::string default_entity_name(Entity entity);
std::string entity_display_name(Entity entity, const ComponentSystem& components);

bool set_entity_name(Entity entity, ComponentSystem& components, const std::string& value);

} // namespace omega

#endif // OMEGA_ENTITY_NAME_HPP
