#include <omega/camera/camera_system.hpp>
#include <omega/camera/matrix_camera.hpp>

#include <omega/core/event/event_system.hpp>
#include <omega/core/component/component_event.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/hierarchy/hierarchy_event.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>

namespace omega
{

CameraSystem::CameraSystem(EventSystem& events, ComponentSystem& components, 
                           HierarchySystem& hierarchy, EntitySystem& entities,
                           TransformSystem& transforms)
    : m_events(events), m_components(components), m_hierarchy(hierarchy), m_entities(entities), m_transforms(transforms)
{
}

void CameraSystem::update() 
{
    // Process camera component events
    const auto& perspective_events = m_events.get_queue<ComponentEvent<PerspectiveCamera>>().get_events();
    const auto& orthogonal_events = m_events.get_queue<ComponentEvent<OrthogonalCamera>>().get_events();

    m_perspective_cache.process_events(perspective_events);
    m_orthogonal_cache.process_events(orthogonal_events);

    // Process world transform events
    const auto& transform_events = m_events.get_queue<WorldTransformChangedEvent>().get_events();
    for (const auto& event : transform_events)
    {
        invalidate(event.entity);
    }
}

CameraData CameraSystem::get_camera_data(Entity entity, CameraType type)
{
    if (!m_entities.is_alive(entity))
        return CameraData{};

    CameraData data{};

    switch (type)
    {
    case CameraType::Perspective:
    {
        const auto* camera = m_components.get<PerspectiveCamera>(entity);
        if (!camera)
            return CameraData{};

        if (const auto* cached = m_perspective_cache.get(entity))
            return *cached;

        data.projection = mtx_perspective_projection(*camera);
        break;
    }

    case CameraType::Orthographic:
    {
        const auto* camera = m_components.get<OrthogonalCamera>(entity);
        if (!camera)
            return CameraData{};

        if (const auto* cached = m_orthogonal_cache.get(entity))
            return *cached;

        data.projection = mtx_orthogonal_projection(*camera);
        break;
    }

    default:
        return CameraData{};
    }

    // Calculate the view matrix from the entity's world transform
    const Matrix4 world_matrix = m_transforms.get_world_matrix(entity);
    data.view = inverse(world_matrix);
    data.view_projection = data.projection * data.view;

    switch (type)
    {
    case CameraType::Perspective:
        m_perspective_cache.set(entity, data);
        break;

    case CameraType::Orthographic:
        m_orthogonal_cache.set(entity, data);
        break;
    }

    return data;
}

CameraData CameraSystem::get_camera_data(Entity entity)
{
    if (!m_entities.is_alive(entity))
        return CameraData{};

    if (m_components.has<PerspectiveCamera>(entity))
        return get_camera_data(entity, CameraType::Perspective);

    if (m_components.has<OrthogonalCamera>(entity))
        return get_camera_data(entity, CameraType::Orthographic);

    return CameraData{};
}

void CameraSystem::invalidate(Entity entity, CameraType type)
{
    switch (type)
    {
    case CameraType::Perspective:
        m_perspective_cache.invalidate(entity);
        break;

    case CameraType::Orthographic:
        m_orthogonal_cache.invalidate(entity);
        break;
    }
}

void CameraSystem::invalidate(Entity entity)
{
    m_perspective_cache.invalidate(entity);
    m_orthogonal_cache.invalidate(entity);
}

} // namespace omega
