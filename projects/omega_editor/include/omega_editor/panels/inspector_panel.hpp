#ifndef OMEGA_EDITOR_INSPECTOR_PANEL_HPP
#define OMEGA_EDITOR_INSPECTOR_PANEL_HPP

#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/inspectors/inspector_registry.hpp>

namespace omega_editor
{

class InspectorPanel : public PanelContent
{
  public:
    InspectorPanel(const EditorSelection& selection, const InspectorRegistry& inspectors);

    const char* title() const override;

    void render() override;

  private:
    const EditorSelection& m_selection;
    InspectorDispatcher m_dispatcher;

    void render_empty_state() const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_INSPECTOR_PANEL_HPP
