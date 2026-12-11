#ifndef OMEGA_EDITOR_TABBED_PANEL_HPP
#define OMEGA_EDITOR_TABBED_PANEL_HPP

#include <omega_editor/layout/panel.hpp>

#include <vector>

namespace omega_editor
{

class PanelContent;

class TabbedPanel : public Panel
{
  public:
    TabbedPanel(PanelSlot& slot, std::string title);

    void add_content(PanelContent& content);
    void select_content(const PanelContent& content);

  protected:
    void render_content() override;

  private:
    std::vector<PanelContent*> m_contents;
    const PanelContent* m_requested_content = nullptr;
    const PanelContent* m_selected_content = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TABBED_PANEL_HPP