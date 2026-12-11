#ifndef OMEGA_EDITOR_INSPECTOR_PANEL_HPP
#define OMEGA_EDITOR_INSPECTOR_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/selection/selection.hpp>

#include <optional>

namespace omega_editor
{

class EntityInspector;
class TextureInspector;
class MaterialInspector;

class InspectorPanel : public PanelContent
{
  public:
    InspectorPanel(const EditorSelection& selection, EntityInspector& entity_inspector,
                   TextureInspector& texture_inspector, MaterialInspector& material_inspector);

    const char* title() const override;

    void render() override;

  private:
    const EditorSelection& m_selection;

    EntityInspector& m_entity_inspector;
    TextureInspector& m_texture_inspector;
    MaterialInspector& m_material_inspector;

    std::optional<omega::Entity> m_last_entity;

    void render_empty_state() const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_INSPECTOR_PANEL_HPP