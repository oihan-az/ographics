#ifndef OMEGA_ATMOSPHERE_SELECTION_HPP
#define OMEGA_ATMOSPHERE_SELECTION_HPP

#include <omega_ecs/entity/entity.hpp>
#include <string_view>

namespace omega
{

class EntitySystem;
class ComponentSystem;

class Scene;

Entity resolve_atmosphere_sun(const EntitySystem& entities, const ComponentSystem& components, const Scene* scene,
                              std::string_view sun_id);

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SELECTION_HPP
