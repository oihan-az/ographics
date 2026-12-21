#ifndef OMEGA_EDITOR_ENTITY_INSPECTOR_HPP
#define OMEGA_EDITOR_ENTITY_INSPECTOR_HPP

#include <functional>
#include <string>

#include <omega_ecs/entity/entity.hpp>

#include <omega_editor/component_editor/component_editor.hpp>
#include <omega_editor/component_editor/component_editor_context.hpp>
#include <omega_editor/widgets/entity_rename.hpp>

#include <optional>
#include <typeindex>

namespace omega
{

class EntitySystem;
class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class ComponentEditorRegistry;
class SceneDocument;
class InspectorRegistry;

class EntityInspector
{
  public:
    EntityInspector(omega::EntitySystem& entities, omega::ComponentSystem& components, SceneDocument& document,
                    ComponentEditorRegistry& registry);

    void render(omega::Entity entity);
    void set_world(omega::EntitySystem& entities, omega::ComponentSystem& components, SceneDocument& document);

    void set_context(ComponentEditorContext ctx);

    void reset();
    void reset_ui();

  private:
    void apply_component_action(omega::Entity entity, bool adding, std::type_index type, const std::string& component,
                                const std::function<void()>& action);
    std::string m_edit_error;

    omega::EntitySystem* m_entities;
    omega::ComponentSystem* m_components;
    SceneDocument* m_document;
    ComponentEditorRegistry& m_registry;

    enum class ComponentAction
    {
        None,
        Add,
        Remove
    };

    ComponentAction m_pending_action = ComponentAction::None;

    std::optional<std::type_index> m_pending_type;

    bool m_confirmation_open = false;

    std::optional<std::type_index> m_navigation_target;

    std::optional<ComponentEditorContext> m_context;

    widgets::EntityRename m_rename;

    void clear_pending_action();
    void dismiss_popups();
    bool m_close_popups = false;
};

void register_entity_inspector(InspectorRegistry& registry, EntityInspector& inspector);

} // namespace omega_editor

#endif // OMEGA_EDITOR_ENTITY_INSPECTOR_HPP
