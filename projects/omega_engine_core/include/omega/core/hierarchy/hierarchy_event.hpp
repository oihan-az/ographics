#ifndef OMEGA_HIERARCHY_EVENT_HPP
#define OMEGA_HIERARCHY_EVENT_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/core/hierarchy/hierarchy_transform_mode.hpp>

namespace omega
{

struct HierarchyParentChangedEvent
{
    Entity child;
    Entity parent;
    HierarchyTransformMode mode = HierarchyTransformMode::KeepWorld;
};

struct HierarchyModifiedEvent
{
    Entity entity;
    Entity old_parent;
    Entity new_parent;
    HierarchyTransformMode mode = HierarchyTransformMode::KeepWorld;
};

} // namespace omega

#endif // OMEGA_HIERARCHY_EVENT_HPP
