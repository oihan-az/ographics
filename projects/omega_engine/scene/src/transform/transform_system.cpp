#include <omega_scene/transform/matrix_transform.hpp>
#include <omega_scene/transform/transform_event.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <omega_ecs/component/component_event.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_event.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_event.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/math/quaternion.hpp>

#include <utility>

namespace omega
{

namespace
{

struct KeepWorldHierarchyRequest
{
    HierarchyChangeId request_id;
};

} // namespace

TransformSystem::TransformSystem(EventSystem& events, ComponentSystem& components, HierarchySystem& hierarchy,
                                 EntitySystem& entities)
    : m_components(components), m_hierarchy(hierarchy), m_entities(entities), m_events(events)
{
}

bool TransformSystem::set_parent_keep_world(Entity child, Entity parent)
{
    const auto result = m_hierarchy.set_parent(child, parent);
    if (result.request_id != 0)
        m_events.publish(KeepWorldHierarchyRequest{result.request_id});

    return result.accepted;
}

bool TransformSystem::clear_parent_keep_world(Entity child)
{
    const auto result = m_hierarchy.clear_parent(child);
    if (result.request_id != 0)
        m_events.publish(KeepWorldHierarchyRequest{result.request_id});

    return result.accepted;
}

void TransformSystem::prepare_hierarchy_changes()
{
    m_hierarchy_snapshots.clear();
    m_keep_world_requests.clear();

    for (const auto& event : m_events.get_queue<KeepWorldHierarchyRequest>().get_events())
        m_keep_world_requests.insert(event.request_id);

    // Capture original transforms before structural changes are applied
    const auto capture = [this](Entity entity, bool keep_world)
    {
        if (!m_entities.is_alive(entity))
            return;

        const HierarchySnapshot original{
            .entity = entity, .old_parent = m_hierarchy.get_parent(entity), .world = std::nullopt};
        auto& snapshot = m_hierarchy_snapshots.try_emplace(entity, original).first->second;

        if (keep_world && !snapshot.world)
            snapshot.world = calculate_world_uncached(entity);
    };

    for (const auto& event : m_events.get_queue<HierarchyParentChangeRequestedEvent>().get_events())
        capture(event.child, m_keep_world_requests.contains(event.request_id));

    // Preserve surviving children's world transforms when a parent is destroyed
    for (const auto& event : m_events.get_queue<EntityRemovedEvent>().get_events())
    {
        for (Entity child : m_hierarchy.get_children(event.entity))
            capture(child, true);
    }
}

void TransformSystem::update()
{
    const auto& events = m_events.get_queue<ComponentEvent<Transform>>().get_events();

    // Synchronize the component cache
    m_cache.process_events(events);

    // Process transform-specific changes
    for (const auto& event : events)
    {
        switch (event.type)
        {
        case ComponentEventType::Added:
        case ComponentEventType::Removed:
        {
            invalidate(event.entity);
            mark_descendants_dirty(event.entity);

            break;
        }

        case ComponentEventType::Modified:
        {
            if (event.origin == ComponentModifiedOrigin::Direct)
            {
                invalidate(event.entity);
                mark_descendants_dirty(event.entity);
            }

            break;
        }
        }
    }

    // Reconcile all pending hierarchy changes after the
    // hierarchy system has applied their final relationships
    apply_hierarchy_changes();
}

Matrix4 TransformSystem::get_world_matrix(Entity entity)
{
    if (!m_entities.is_alive(entity))
        return Matrix4(1.0f);

    const Transform* transform = m_components.get<Transform>(entity);
    const Entity parent = m_hierarchy.get_parent(entity);

    // Without a local transform, inherit the parent's world matrix
    if (!transform)
    {
        return parent.is_valid() ? get_world_matrix(parent) : Matrix4(1.0f);
    }

    if (const Matrix4* cached = m_cache.get(entity))
        return *cached;

    const Matrix4 local_matrix = mtx_transform(*transform);
    Matrix4 world_matrix = local_matrix;
    if (parent.is_valid())
        world_matrix = get_world_matrix(parent) * local_matrix;

    m_cache.set(entity, world_matrix);

    return world_matrix;
}

Matrix4 TransformSystem::calculate_world_uncached(Entity entity)
{
    Matrix4 local_matrix{1.0f};
    if (const auto* transform = m_components.get<Transform>(entity))
        local_matrix = mtx_transform(*transform);

    const Entity parent = m_hierarchy.get_parent(entity);
    if (!parent.is_valid())
        return local_matrix;

    return calculate_world_uncached(parent) * local_matrix;
}

void TransformSystem::apply_hierarchy_changes()
{
    // Resolve spatial policy from the last committed structural change
    const auto& events = m_events.get_queue<HierarchyModifiedEvent>().get_events();
    for (const auto& event : events)
    {
        const auto it = m_hierarchy_snapshots.find(event.entity);
        if (it != m_hierarchy_snapshots.end())
            it->second.keep_world = event.request_id == 0 || m_keep_world_requests.contains(event.request_id);
    }

    std::unordered_set<Entity, EntityHash> processed;
    for (const auto& [key, snapshot] : m_hierarchy_snapshots)
        apply_hierarchy_change(snapshot.entity, processed);

    m_hierarchy_snapshots.clear();
}

void TransformSystem::apply_hierarchy_change(Entity entity, std::unordered_set<Entity, EntityHash>& processed)
{
    if (!processed.insert(entity).second)
        return;

    const auto it = m_hierarchy_snapshots.find(entity);
    if (it == m_hierarchy_snapshots.end())
        return;

    if (!m_entities.is_alive(entity))
        return;

    const HierarchySnapshot& snapshot = it->second;

    // Read the final parent
    const Entity new_parent = m_hierarchy.get_parent(entity);

    // Resolve the new parent first if it was also reparented
    // This ensures the new parent's local transform has already
    // been adjusted before calculating the child's new local
    if (new_parent.is_valid() && m_hierarchy_snapshots.contains(new_parent))
    {
        apply_hierarchy_change(new_parent, processed);
    }

    // The hierarchy might have received multiple requests
    // that ultimately left the original parent unchanged
    if (snapshot.old_parent == new_parent)
        return;

    // Preserve the local transform
    if (!snapshot.keep_world || !snapshot.world)
    {
        invalidate(entity);
        mark_descendants_dirty(entity);
        return;
    }

    Transform* transform = m_components.get<Transform>(entity);
    if (!transform)
    {
        // An entity without a local transform cannot compensate
        // for a new parent, so its inherited world matrix changes
        invalidate(entity);
        mark_descendants_dirty(entity);
        return;
    }

    const Matrix4 parent_world = new_parent.is_valid() ? calculate_world_uncached(new_parent) : Matrix4(1.0f);

    // Preserve the entity's original world transform
    const Matrix4 new_local = omega::inverse(parent_world) * snapshot.world.value();

    Vector3 position;
    Quaternion rotation;
    Vector3 scale;
    Vector3 skew;
    Vector4 perspective;

    if (!omega::decompose(new_local, scale, rotation, position, skew, perspective))
    {
        // If the new local matrix cannot be decomposed,
        // preserve cache correctness even though world
        // preservation could not be completed
        invalidate(entity);
        mark_descendants_dirty(entity);
        return;
    }

    transform->position = position;
    transform->rotation = omega::normalize(rotation);
    transform->scale = scale;

    // The local transform was adjusted by the hierarchy system's
    // structural change, not directly by the user
    m_components.mark_dirty<Transform>(entity, ComponentModifiedOrigin::Propagated);

    // Invalidate immediately. The next query recomputes the
    // same world transform from the new parent and local matrix
    invalidate_cache(entity);

    // No descendant propagation is needed on success because
    // the entity's world transform was preserved
}

void TransformSystem::invalidate_cache(Entity entity)
{
    m_cache.invalidate(entity);
}

void TransformSystem::invalidate(Entity entity)
{
    if (!m_entities.is_alive(entity))
        return;

    invalidate_cache(entity);

    // Notify systems interested in world-transform changes
    m_events.publish(WorldTransformChangedEvent{entity});
}

void TransformSystem::mark_hierarchy_dirty(Entity entity)
{
    if (!m_entities.is_alive(entity))
        return;

    // Immediately invalidate the world-matrix cache
    invalidate(entity);

    // Publish the propagated component modification
    if (m_components.has<Transform>(entity))
    {
        m_components.mark_dirty<Transform>(entity, ComponentModifiedOrigin::Propagated);
    }

    for (Entity child : m_hierarchy.get_children(entity))
        mark_hierarchy_dirty(child);
}

void TransformSystem::mark_descendants_dirty(Entity entity)
{
    for (Entity child : m_hierarchy.get_children(entity))
        mark_hierarchy_dirty(child);
}

} // namespace omega
