#ifndef OMEGA_HIERARCHY_HPP
#define OMEGA_HIERARCHY_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_ecs/hierarchy/hierarchy_event.hpp>
#include <omega_ecs/entity/entity_indexer.hpp>
#include <omega/core/container/sparse_set.hpp>

#include <vector>

namespace omega
{

class EventSystem;
class EntitySystem;

struct HierarchyChangeResult
{
    bool accepted = false;
    // Zero identifies an accepted no-op or a rejected request
    HierarchyChangeId request_id = 0;

    explicit operator bool() const { return accepted; }
};

class HierarchySystem
{
  public:
    HierarchySystem(EventSystem& events, EntitySystem& entities);

    void update();

    HierarchyChangeResult set_parent(Entity child, Entity parent);
    HierarchyChangeResult clear_parent(Entity child);

    bool has_parent(Entity entity) const;

    Entity get_parent(Entity entity) const;
    const std::vector<Entity>& get_children(Entity entity) const;

  private:
    struct PendingParentChange
    {
        Entity child;
        Entity parent;
        bool has_parent;
        HierarchyChangeId request_id = 0;
    };
    SparseSetContainer<PendingParentChange, Entity> m_pending_parent_changes;
    HierarchyChangeId m_next_request_id = 1;

    Entity get_effective_parent(Entity entity) const;
    bool would_create_cycle(Entity child, Entity parent) const;

    void remove_child_from_parent(Entity child, Entity parent);
    void add_child_to_parent(Entity child, Entity parent);
    void remove_relationship(Entity child);
    void apply_parent_change(const PendingParentChange& change);

    SparseSetContainer<Entity, Entity> m_parents;
    SparseSetContainer<std::vector<Entity>, Entity> m_children;

    // Events
    EventSystem& m_events;

    // Entities
    EntitySystem& m_entities;
};

} // namespace omega

#endif // OMEGA_HIERARCHY_HPP
