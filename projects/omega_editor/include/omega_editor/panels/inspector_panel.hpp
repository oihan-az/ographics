#ifndef OMEGA_EDITOR_INSPECTOR_PANEL_HPP
#define OMEGA_EDITOR_INSPECTOR_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>

#include <optional>

namespace omega_editor
{

class EntityInspector;
class EditorCameraInspector;

class InspectorPanel : public PanelContent
{
  public:
    InspectorPanel(const EditorSelection& selection, const omega::Entity& camera_entity,
                   EntityInspector& entity_inspector, EditorCameraInspector& camera_inspector,
                   const AssetSelectionRegistry& assets);

    const char* title() const override;

    void render() override;

  private:
    const EditorSelection& m_selection;

    const omega::Entity& m_camera_entity;

    EntityInspector& m_entity_inspector;
    EditorCameraInspector& m_camera_inspector;
    const AssetSelectionRegistry& m_assets;

    std::optional<omega::Entity> m_last_entity;

    void render_empty_state() const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_INSPECTOR_PANEL_HPP
