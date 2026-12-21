#ifndef OMEGA_TRANSFORM_SYSTEM_HPP
#define OMEGA_TRANSFORM_SYSTEM_HPP

#include <omega_ecs/component/component_cache.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega_ecs/hierarchy/hierarchy_event.hpp>
#include <omega/core/math/matrix4.hpp>

#include <omega_scene/transform/transform.hpp>

#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace omega
{

class EventSystem;
class ComponentSystem;
class HierarchySystem;
class EntitySystem;

class TransformSystem
{
  public:
    TransformSystem(EventSystem& events, ComponentSystem& components, HierarchySystem& hierarchy,
                    EntitySystem& entities);

    // Queue structural changes that preserve the original world transform
    bool set_parent_keep_world(Entity child, Entity parent);
    bool clear_parent_keep_world(Entity child);

    void prepare_hierarchy_changes();
    void update();

    Matrix4 get_world_matrix(Entity entity);

    // Refresh a leaf transform changed after the world update
    void invalidate_cache(Entity entity);

  private:
    void invalidate(Entity entity);
    void mark_hierarchy_dirty(Entity entity);
    void mark_descendants_dirty(Entity entity);

    Matrix4 calculate_world_uncached(Entity entity);
    void apply_hierarchy_changes();
    void apply_hierarchy_change(Entity entity, std::unordered_set<Entity, EntityHash>& processed);

  private:
    ComponentCache<Transform, Matrix4> m_cache;

    struct HierarchySnapshot
    {
        Entity entity;
        Entity old_parent;
        std::optional<Matrix4> world;
        bool keep_world = false;
    };
    std::unordered_map<Entity, HierarchySnapshot, EntityHash> m_hierarchy_snapshots;
    std::unordered_set<HierarchyChangeId> m_keep_world_requests;

    ComponentSystem& m_components;
    HierarchySystem& m_hierarchy;
    EntitySystem& m_entities;
    EventSystem& m_events;
};

} // namespace omega

#endif // OMEGA_TRANSFORM_SYSTEM_HPP
