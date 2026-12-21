#ifndef OMEGA_EDITOR_CAMERA_INSPECTOR_HPP
#define OMEGA_EDITOR_CAMERA_INSPECTOR_HPP

#include <omega_ecs/entity/entity.hpp>

namespace omega
{

class Engine;

} // namespace omega

namespace omega_editor
{

class EditorCameraControls;
class ComponentEditorRegistry;
class InspectorRegistry;

class EditorCameraInspector
{
  public:
    EditorCameraInspector(omega::Engine& engine, EditorCameraControls& controls, ComponentEditorRegistry& registry);

    void render(omega::Entity entity);

  private:
    omega::Engine& m_engine;
    EditorCameraControls& m_controls;
    ComponentEditorRegistry& m_registry;

    bool m_navigation_initialized = false;

    void render_header(omega::Entity entity);
    void render_components(omega::Entity entity);
    void render_navigation_settings();
    void render_navigation_bindings();
};

void register_editor_camera_inspector(InspectorRegistry& registry, const omega::Entity& camera_entity,
                                      EditorCameraInspector& inspector, const bool& in_prefab_mode);

} // namespace omega_editor

#endif // OMEGA_EDITOR_CAMERA_INSPECTOR_HPP
