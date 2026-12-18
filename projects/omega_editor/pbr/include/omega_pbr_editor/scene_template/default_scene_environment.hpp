#ifndef OMEGA_EDITOR_DEFAULT_SCENE_ENVIRONMENT_HPP
#define OMEGA_EDITOR_DEFAULT_SCENE_ENVIRONMENT_HPP

namespace omega
{

class EntitySystem;
class ComponentSystem;

} // namespace omega

namespace omega_editor
{

void create_default_scene_environment(omega::EntitySystem& entities, omega::ComponentSystem& components);

} // namespace omega_editor

#endif // OMEGA_EDITOR_DEFAULT_SCENE_ENVIRONMENT_HPP
