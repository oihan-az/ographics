#ifndef OMEGA_EDITOR_EDITING_WORLD_HPP
#define OMEGA_EDITOR_EDITING_WORLD_HPP

#include <omega_ecs/entity/entity.hpp>

namespace omega
{
class EntitySystem;
class ComponentSystem;
class EventSystem;
class HierarchySystem;
class TransformSystem;
class CameraSystem;
} // namespace omega

namespace omega_editor
{

class SceneDocument;
using PreviewEnvironment = omega::Entity (*)(omega::EntitySystem&, omega::ComponentSystem&);

struct EditingWorld
{
    omega::EntitySystem& entities;
    omega::ComponentSystem& components;
    omega::EventSystem& events;
    omega::HierarchySystem& hierarchy;
    omega::TransformSystem& transforms;
    omega::CameraSystem& cameras;
    SceneDocument& document;
    omega::Entity camera;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_EDITING_WORLD_HPP
