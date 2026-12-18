#ifndef OMEGA_CAMERA_SYSTEM_HPP
#define OMEGA_CAMERA_SYSTEM_HPP

#include <omega_ecs/component/component_cache.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega/core/math/matrix4.hpp>

#include <omega_graphics/camera/camera.hpp>
#include <omega_graphics/camera/camera_type.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_scene/transform/transform_event.hpp>

namespace omega
{

class EventSystem;
class ComponentSystem;
class HierarchySystem;
class EntitySystem;
class TransformSystem;

struct CameraData
{
    Matrix4 view{1.0f};
    Matrix4 projection{1.0f};
    Matrix4 view_projection{1.0f};
};

class CameraSystem
{
  public:
    explicit CameraSystem(EventSystem& events, ComponentSystem& components, HierarchySystem& hierarchy,
                          EntitySystem& entities, TransformSystem& transforms);

    void update();

    CameraData get_camera_data(Entity entity, CameraType type);
    CameraData get_camera_data(Entity entity);
    void invalidate(Entity entity, CameraType type);

  private:
    void invalidate(Entity entity);

  private:
    ComponentCache<PerspectiveCamera, CameraData> m_perspective_cache;
    ComponentCache<OrthogonalCamera, CameraData> m_orthogonal_cache;

    TransformSystem& m_transforms;
    ComponentSystem& m_components;
    HierarchySystem& m_hierarchy;
    EntitySystem& m_entities;
    EventSystem& m_events;
};

} // namespace omega

#endif // OMEGA_CAMERA_SYSTEM_HPP
