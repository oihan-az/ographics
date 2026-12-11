#ifndef OMEGA_EDITOR_PANEL_HIERARCHY_HPP
#define OMEGA_EDITOR_PANEL_HIERARCHY_HPP

#include <omega/core/entity/entity.hpp>
#include <omega_editor/layout/panel_content.hpp>

#include <optional>

namespace omega
{

class Engine;
struct HierarchySystem;

} // namespace omega

namespace omega_editor
{

class ComponentEditorRegistry;

class HierarchyPanel : public PanelContent
{
  public:
    HierarchyPanel(omega::Engine& engine, omega::Entity& selected_entity, omega::Entity& excluded_entity,
                   ComponentEditorRegistry& registry);

    const char* title() const override;
    void render() override;

  private:
    struct PendingReparent
    {
        omega::Entity entity;
        std::optional<omega::Entity> parent;
    };

    omega::Engine& m_engine;
    omega::Entity& m_selected_entity;
    omega::Entity& m_excluded_entity;

    std::optional<omega::Entity> m_pending_delete;
    std::optional<PendingReparent> m_pending_reparent;

    void render_toolbar();

    void render_entity(omega::Entity entity, omega::HierarchySystem& hierarchy, int depth);

    void render_empty_space(bool has_entities, bool show_root_hint = false);
    float m_tree_content_height = 0.0f;

    void apply_pending_actions();

    ComponentEditorRegistry& m_registry;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_HIERARCHY_HPP