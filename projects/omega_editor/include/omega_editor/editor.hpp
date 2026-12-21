#ifndef OMEGA_EDITOR_HPP
#define OMEGA_EDITOR_HPP

#include <omega_editor/editor_module.hpp>

#include <omega_ecs/entity/entity.hpp>

#include <omega_editor/selection/selection.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/inspectors/inspector_registry.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <omega_editor/layout/main_menu_bar.hpp>
#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/layout/panel.hpp>
#include <omega_editor/layout/panel_slot.hpp>
#include <omega_editor/layout/tabbed_panel.hpp>
#include <omega_editor/layout/viewport_toolbar.hpp>
#include <omega_editor/layout/status_bar.hpp>

#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/panels/performance_panel.hpp>
#include <omega_editor/panels/render_features_panel.hpp>
#include <omega_editor/panels/asset_settings_panel.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>
#include <omega_editor/panels/console_panel.hpp>
#include <omega_editor/panels/recording_panel.hpp>
#include <omega_editor/inspectors/prefab_inspector.hpp>

#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/inspectors/mesh_inspector.hpp>
#include <omega_editor/inspectors/texture_inspector.hpp>
#include <omega_editor/inspectors/material_inspector.hpp>
#include <omega_editor/inspectors/editor_camera_inspector.hpp>
#include <omega_editor/panels/inspector_panel.hpp>

#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <omega_editor/component_highlight/component_highlight_registry.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>
#include <omega_editor/rendering/selection_highlight_settings.hpp>

#include <omega_editor/camera/editor_camera_controller.hpp>
#include <omega_editor/camera/editor_camera_controls.hpp>
#include <omega_editor/gizmos/transform_gizmo.hpp>

#include <omega/engine/engine.hpp>

#include <oplatform/file_drop_source.hpp>

#include <omega_importing/asset_file_importer.hpp>

#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include <optional>

namespace omega_editor
{

class ImGuiLayer;
class PreviewRenderer;
class EditorPipeline;
struct EditorWorkspacePreferences;
class SceneDocument;
class RenderedThumbnailCache;
class TextureThumbnailCache;

class Editor
{
  public:
    Editor(omega::Engine& engine, SceneDocument& document, omega::importing::AssetFileImporter& importer,
           std::span<const EditorModule> modules, ConsoleLog& log);
    ~Editor();

    void initialize();
    void note_saved_scene(const std::filesystem::path& relative) { m_asset_browser.note_saved_scene(relative); }
    void render(const RecentProjects& recent_projects, std::string_view scene_name, bool scene_dirty, bool assets_dirty,
                bool input_blocked = false);

    void apply_pending_hierarchy_delete();
    EditingWorld editing_world() const;
    bool in_prefab_mode() const { return m_in_prefab_mode; }
    void process_mode_request(const std::function<void(std::string)>& install_pipeline);
    void update_editing_world();
    void request_scene_mode();
    void render_previews();
    void update_texture_thumbnails();

    void set_pipeline(EditorPipeline& pipeline);
    void apply_preferences(const EditorWorkspacePreferences& settings);
    EditorWorkspacePreferences preferences() const;
    void render_asset_settings(omega::AssetBudget& budget);
    void apply_asset_settings(const omega::AssetBudget& budget);

    std::string_view active_scene_pipeline() const;
    void set_active_scene_pipeline(std::string id);
    void request_scene_pipeline(std::string_view id);
    std::optional<std::string> take_scene_pipeline_request();
    std::optional<ProjectMenuRequest> take_project_request();
    std::optional<SceneMenuAction> take_scene_request();
    std::optional<std::filesystem::path> take_browser_scene_request();

    void set_imgui_layer(ImGuiLayer& imgui);

    omega::Entity editor_camera() const;
    void reset_scene_selection();
    const CameraViewport& camera_viewport() const;
    RecordingPanel& recording_panel() { return m_recording_panel; }
    bool camera_changed() const;

    const SelectionHighlightSettings& highlight_settings() const;
    const HighlightDrawList& highlight_draw_list() const;

  private:
    omega::Engine& m_engine;
    SceneDocument& m_document;
    std::span<const EditorModule> m_modules;
    const EditorModule* m_preview_module = nullptr;
    AssetAuthoringRegistry m_asset_authoring{m_engine.project_assets(), m_engine.asset_serializers()};

    EditorPipeline* m_pipeline = nullptr;
    std::string m_active_scene_pipeline;
    std::optional<std::string> m_requested_scene_pipeline;
    std::optional<ProjectMenuRequest> m_project_request;
    std::optional<SceneMenuAction> m_scene_request;

    oplatform::FileDropSource m_file_drops{m_engine.platform().window()};
    omega::importing::AssetFileImporter& m_asset_importer;

    std::vector<std::string> m_import_errors;
    bool m_open_import_errors = false;

    void process_file_drops();
    void render_import_errors();

    std::unique_ptr<PreviewRenderer> m_preview_renderer;
    std::unique_ptr<TextureThumbnailCache> m_texture_thumbnails;
    std::unique_ptr<RenderedThumbnailCache> m_rendered_thumbnails;

    void begin_preview_frame();

    EditorSelection m_selection;
    AssetSelectionRegistry m_asset_selection;
    InspectorRegistry m_inspectors;
    void register_inspectors();
    void register_asset_selection_handlers();
    bool m_inspect_pipeline = false;
    void record_asset_lifecycle(std::string label, std::span<const omega::ErasedHandle> handles, bool created);
    void validate_selection();

    void create_editor_camera();
    omega::Entity m_camera_entity;
    bool m_camera_changed = false;
    bool m_in_prefab_mode = false;
    bool m_leave_requested = false;
    bool m_confirm_leave = false;
    bool m_apply_prefab_requested = false;
    Selection m_scene_selection;
    CameraSelection m_scene_camera;
    ViewportDisplayMode m_scene_display_mode = ViewportDisplayMode::Workspace;
    std::string m_mode_error;
    void bind_editing_world();
    void render_mode_bar(PanelBounds& bounds, bool input_blocked);
    bool validate_camera_selection();

    ComponentEditorRegistry m_component_editors;
    RenderFeatureEditorRegistry m_render_feature_editors;
    MaterialEditorRegistry m_material_editors;
    ComponentHighlightRegistry m_component_highlights;

    SelectionHighlightSettings m_highlight_settings;
    HighlightDrawList m_highlight_draw_list;
    void update_selection_highlights();

    PanelSlot m_left_slot{PanelAnchor::Left, {{0.20f, 0.15f, 0.35f}, {}}};
    PanelSlot m_right_slot{PanelAnchor::Right, {{0.20f, 0.15f, 0.35f}, {}}};
    PanelSlot m_bottom_slot{PanelAnchor::Bottom, {{}, {0.40f, 0.20f, 0.45f}}};

    Panel m_hierarchy_panel{m_left_slot, "Hierarchy"};
    TabbedPanel m_inspector_panel{m_right_slot, "Inspector"};
    TabbedPanel m_assets_panel{m_bottom_slot, "Workspace"};

    CameraViewport m_camera_viewport;
    RecordingPanel m_recording_panel{m_engine, m_document, m_camera_viewport, m_camera_entity};
    std::optional<ViewportDisplayMode> m_pending_display_mode;

    MainMenuBar m_main_menu_bar;
    StatusBar m_status_bar;
    void render_status_bar(const PanelBounds& bounds, bool input_blocked);

    EditorCameraControls m_editor_camera_controls;
    EditorCameraController m_editor_camera_controller;
    void update_editor_camera();
    void cancel_camera_navigation();

    HierarchyPanel m_hierarchy_content{
        m_engine, m_document, m_selection, m_camera_entity, m_component_editors, m_asset_authoring, m_asset_selection};
    EntityInspector m_entity_inspector{m_engine.entities(), m_engine.components(), m_document, m_component_editors};
    MeshInspector m_mesh_inspector{m_engine.graphics().assets()};
    TextureInspector m_texture_inspector{m_engine.graphics().assets()};
    MaterialInspector m_material_inspector{m_engine.graphics().assets(), m_document};
    PrefabInspector m_prefab_inspector{m_engine.prefabs(), m_engine.component_serializers(), m_document};
    EditorCameraInspector m_camera_inspector{m_engine, m_editor_camera_controls, m_component_editors};
    InspectorPanel m_inspector_content{m_selection, m_inspectors};
    PerformancePanel m_performance_content{m_engine.performance(), m_engine.graphics().renderer(),
                                           m_engine.graphics().gpu_memory_monitor(), m_engine.graphics().assets()};
    RenderFeaturesPanel m_render_features_content{m_render_feature_editors, m_document};
    AssetBrowserPanel m_asset_browser{m_engine,         m_material_editors,  m_selection,
                                      m_asset_importer, m_hierarchy_content, m_asset_authoring};
    ConsolePanel m_console_panel;
    AssetSettingsPanel m_asset_settings_content;

    void render_panels(const PanelBounds& work_area);

    ViewportToolbar m_viewport_toolbar;
    ViewportRect camera_viewport_area(const PanelBounds& work_area) const;

    TransformGizmo m_transform_gizmo;
    void render_transform_gizmo();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_HPP
