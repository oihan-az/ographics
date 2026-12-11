#ifndef OMEGA_EDITOR_HPP
#define OMEGA_EDITOR_HPP

#include <omega/core/entity/entity.hpp>

#include <omega_editor/selection/selection.hpp>

#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/layout/panel.hpp>
#include <omega_editor/layout/panel_slot.hpp>
#include <omega_editor/layout/tabbed_panel.hpp>
#include <omega_editor/layout/viewport_toolbar.hpp>
#include <omega_editor/layout/status_bar.hpp>

#include <omega_editor/panels/editor_camera_panel.hpp>
#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/panels/performance_panel.hpp>
#include <omega_editor/panels/render_features_panel.hpp>
#include <omega_editor/panels/texture_assets_panel.hpp>
#include <omega_editor/panels/material_assets_panel.hpp>

#include <omega_editor/selection/selection.hpp>
#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/inspectors/texture_inspector.hpp>
#include <omega_editor/inspectors/material_inspector.hpp>
#include <omega_editor/panels/inspector_panel.hpp>

#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <omega_editor/camera/editor_camera_controller.hpp>
#include <omega_editor/camera/editor_camera_controls.hpp>
#include <omega_editor/gizmos/transform_gizmo.hpp>

#include <omega/engine/engine.hpp>
#include <omega/material/material_usage.hpp>

#include <orenderer/renderer.hpp>

namespace ogfx
{
class CommandPool;
class CommandBuffer;
class Fence;
} // namespace ogfx

namespace orenderer
{
class RenderPipeline;
} // namespace orenderer

namespace omega_editor
{

class ImGuiLayer;
class PreviewPipeline;
class MaterialThumbnailCache;
class TextureThumbnailCache;

class Editor
{
  public:
    Editor(omega::Engine& engine);
    ~Editor();

    void initialize();
    void render();

    void render_previews();

    void set_pipeline(orenderer::RenderPipeline& pipeline);

    void set_imgui_layer(ImGuiLayer& imgui);

    omega::Entity editor_camera() const;
    const CameraViewport& camera_viewport() const;
    bool camera_changed() const;

  private:
    omega::Engine& m_engine;

    // Preview rendering
    struct PreviewFrame
    {
        std::unique_ptr<ogfx::CommandPool> command_pool;
        std::unique_ptr<ogfx::CommandBuffer> command_buffer;
        std::unique_ptr<ogfx::CommandBuffer> upload_command_buffer;
        std::unique_ptr<ogfx::Fence> in_flight;
    };

    omega::MaterialUsage m_preview_material_usage;
    orenderer::Renderer m_preview_renderer;
    PreviewPipeline* m_preview_pipeline = nullptr;
    std::vector<PreviewFrame> m_preview_frames;
    uint64_t m_preview_frame_index = 0;

    void initialize_preview_renderer();

    std::unique_ptr<TextureThumbnailCache> m_texture_thumbnails;
    std::unique_ptr<MaterialThumbnailCache> m_material_thumbnails;

    void begin_preview_frame();

    EditorSelection m_selection;
    Selection m_last_selection;
    void validate_selection();

    void create_editor_camera();
    omega::Entity m_camera_entity;
    bool m_camera_changed = false;
    bool validate_camera_selection();

    ComponentEditorRegistry m_component_editors;
    RenderFeatureEditorRegistry m_render_feature_editors;
    MaterialEditorRegistry m_material_editors;

    PanelSlot m_left_slot{PanelAnchor::Left, {{0.20f, 0.15f, 0.35f}, {}}};
    PanelSlot m_right_slot{PanelAnchor::Right, {{0.20f, 0.15f, 0.35f}, {}}};
    PanelSlot m_bottom_slot{PanelAnchor::Bottom, {{}, {0.40f, 0.20f, 0.45f}}};

    Panel m_hierarchy_panel{m_left_slot, "Hierarchy"};
    TabbedPanel m_properties_panel{m_right_slot, "Properties"};
    TabbedPanel m_assets_panel{m_bottom_slot, "Assets"};

    CameraViewport m_camera_viewport;

    StatusBar m_status_bar;
    void render_status_bar(const PanelBounds& bounds);

    EditorCameraControls m_editor_camera_controls;
    EditorCameraController m_editor_camera_controller;
    void update_editor_camera();

    HierarchyPanel m_hierarchy_content{m_engine, m_selection, m_camera_entity, m_component_editors};
    EntityInspector m_entity_inspector{m_engine, m_component_editors};
    TextureInspector m_texture_inspector{m_engine.graphics().textures(), m_engine.graphics().gpu_textures()};
    MaterialInspector m_material_inspector{m_engine.graphics().materials()};
    InspectorPanel m_inspector_content{m_selection, m_entity_inspector, m_texture_inspector, m_material_inspector};
    EditorCameraPanel m_editor_camera_content{m_engine, m_camera_entity, m_editor_camera_controls, m_component_editors};
    PerformancePanel m_performance_content{m_engine.performance(), m_engine.graphics().renderer(), m_engine.graphics().gpu_memory_monitor()};
    RenderFeaturesPanel m_render_features_content{m_render_feature_editors};
    TextureAssetsPanel m_texture_assets_content{m_engine.graphics().textures(), m_engine.graphics().gpu_textures(), m_selection};
    MaterialAssetsPanel m_material_assets_content{m_engine.graphics().materials(), m_engine.graphics().materials_usage(), m_material_editors, m_selection};

    void render_panels(const PanelBounds& work_area);

    ViewportToolbar m_viewport_toolbar;
    void update_camera_viewport(const PanelBounds& work_area);

    TransformGizmo m_transform_gizmo;
    void render_transform_gizmo();
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_HPP