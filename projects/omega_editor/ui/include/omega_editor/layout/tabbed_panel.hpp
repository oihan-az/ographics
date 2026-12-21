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
    void set_unsaved_status(bool dirty) { m_unsaved = dirty; }
    void select_content(const PanelContent& content);
    void set_only_content(PanelContent* content) { m_only_content = content; }

    [[nodiscard]] PanelContent* file_drop_target(double x, double y) const;
    void clear_file_drop_target();

  protected:
    void render_content() override;

  private:
    bool m_unsaved = false;
    PanelContent* m_only_content = nullptr;
    std::vector<PanelContent*> m_contents;
    const PanelContent* m_requested_content = nullptr;
    const PanelContent* m_selected_content = nullptr;

    PanelContent* m_file_drop_content = nullptr;
    PanelBounds m_file_drop_bounds;
    void record_file_drop_target(PanelContent& content);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TABBED_PANEL_HPP
