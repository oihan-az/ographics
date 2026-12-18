#ifndef OMEGA_ATMOSPHERE_SELECTION_HPP
#define OMEGA_ATMOSPHERE_SELECTION_HPP

#include <omega/core/entity/entity.hpp>

namespace omega
{

class EntitySystem;
class ComponentSystem;

// Keep the current atmosphere if valid, otherwise select the lowest entity index
Entity select_atmosphere(const EntitySystem& entities, const ComponentSystem& components, Entity current);

} // namespace omega

#endif // OMEGA_ATMOSPHERE_SELECTION_HPP
