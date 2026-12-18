#ifndef OMEGA_HIERARCHY_EVENT_HPP
#define OMEGA_HIERARCHY_EVENT_HPP

#include <omega_ecs/entity/entity.hpp>

#include <cstdint>

namespace omega
{

using HierarchyChangeId = uint64_t;

struct HierarchyParentChangeRequestedEvent
{
    Entity child;
    Entity parent;
    HierarchyChangeId request_id = 0;
};

struct HierarchyModifiedEvent
{
    Entity entity;
    Entity old_parent;
    Entity new_parent;
    // Zero identifies an automatic change caused by entity destruction
    HierarchyChangeId request_id = 0;
};

} // namespace omega

#endif // OMEGA_HIERARCHY_EVENT_HPP
