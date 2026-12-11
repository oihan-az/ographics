#ifndef OMEGA_EDITOR_PANEL_HIERARCHY_HPP
#define OMEGA_EDITOR_PANEL_HIERARCHY_HPP

#include <omega/core/entity/entity.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/widgets/entity_rename.hpp>
#include <omega_editor/selection/selection.hpp>

#include <optional>
#include <unordered_set>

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
    HierarchyPanel(omega::Engine& engine, EditorSelection& selection, omega::Entity& excluded_entity,
                   ComponentEditorRegistry& registry);

    const char* title() const override;
    void render() override;

  private:
    struct PendingReparent
    {
        omega::Entity entity;
        std::optional<omega::Entity> parent;
    };

    enum class DeleteMode
    {
        Entity,
        Hierarchy
    };

    struct PendingDelete
    {
        omega::Entity entity;
        DeleteMode mode = DeleteMode::Entity;
    };

    omega::Engine& m_engine;
    EditorSelection& m_selection;
    omega::Entity& m_excluded_entity;

    omega::Entity selected_entity() const;

    std::optional<PendingDelete> m_pending_delete;
    std::optional<PendingReparent> m_pending_reparent;

    // Entity renaming
    widgets::EntityRename m_rename;

    std::optional<omega::Entity> m_rename_request;

    bool m_rename_rendered = false;

    // Entity search
    std::string m_search_query;

    std::unordered_set<omega::Entity, omega::EntityHash> m_search_visible;

    void render_toolbar();

    void render_entity(omega::Entity entity, omega::HierarchySystem& hierarchy, int depth);

    void render_empty_space(bool has_entities, bool show_root_hint = false);
    float m_tree_content_height = 0.0f;

    void delete_entity(const PendingDelete& action);
    void apply_pending_actions();

    bool render_search();

    void rebuild_search_results(omega::HierarchySystem& hierarchy);

    bool collect_search_matches(omega::Entity entity, omega::HierarchySystem& hierarchy);

    bool is_entity_visible(omega::Entity entity) const;

    ComponentEditorRegistry& m_registry;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_HIERARCHY_HPP