#ifndef OMEGA_EDITOR_PANEL_HIERARCHY_HPP
#define OMEGA_EDITOR_PANEL_HIERARCHY_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_editor/editing_world.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/widgets/entity_rename.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>

namespace omega
{

class Engine;
class HierarchySystem;

} // namespace omega

namespace omega_editor
{

class ComponentEditorRegistry;
class SceneDocument;
class AssetAuthoringRegistry;
class AssetSelectionRegistry;

class HierarchyPanel : public PanelContent
{
  public:
    HierarchyPanel(omega::Engine& engine, SceneDocument& document, EditorSelection& selection,
                   omega::Entity& excluded_entity, ComponentEditorRegistry& registry, AssetAuthoringRegistry& authoring,
                   AssetSelectionRegistry& asset_selection);

    const char* title() const override;
    void render() override;
    void apply_pending_delete();
    void set_editing_world(EditingWorld world, bool prefab_mode);
    bool can_create_prefab(omega::Entity root) const;
    std::optional<omega::PrefabHandle> create_prefab(omega::Entity root);
    void set_scene_state(std::string_view name, bool dirty);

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

    struct PendingPrefabInstantiation
    {
        omega::PrefabHandle prefab;
        std::optional<omega::Entity> parent;
    };

    std::optional<PendingPrefabInstantiation> m_pending_prefab_instantiation;
    std::optional<omega::Entity> m_pending_prefab_capture;
    std::optional<omega::Entity> m_pending_prefab_disconnect;
    std::string m_prefab_error;

    AssetAuthoringRegistry& m_authoring;
    AssetSelectionRegistry& m_asset_selection;
    omega::Engine& m_engine;
    SceneDocument& m_scene_document;
    std::optional<EditingWorld> m_editing_world;
    bool m_prefab_mode = false;
    EditingWorld world() const;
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

    std::string m_scene_name = "Untitled";
    bool m_scene_dirty = true;

    void render_toolbar();

    void render_entity(omega::Entity entity, omega::HierarchySystem& hierarchy, int depth);

    void render_empty_space(bool has_entities, bool show_root_hint = false);
    float m_tree_content_height = 0.0f;

    void delete_entity(const PendingDelete& action);
    void apply_pending_actions();

    void rebuild_search_results(omega::HierarchySystem& hierarchy);

    bool collect_search_matches(omega::Entity entity, omega::HierarchySystem& hierarchy);

    bool is_entity_visible(omega::Entity entity) const;

    // Drag and drop
    std::optional<omega::Entity> m_open_after_drop;
    void accept_drop(std::optional<omega::Entity> parent);
    void instantiate_prefab(const PendingPrefabInstantiation& action);

    ComponentEditorRegistry& m_registry;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PANEL_HIERARCHY_HPP
