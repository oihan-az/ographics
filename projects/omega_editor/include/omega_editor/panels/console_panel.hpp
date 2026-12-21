#ifndef OMEGA_EDITOR_CONSOLE_PANEL_HPP
#define OMEGA_EDITOR_CONSOLE_PANEL_HPP

#include <omega_editor/console/console_log.hpp>
#include <omega_editor/layout/panel_content.hpp>

namespace omega_editor
{

class ConsolePanel : public PanelContent
{
  public:
    explicit ConsolePanel(ConsoleLog& log);
    const char* title() const override;
    void render() override;
    ConsoleCounts counts() const { return m_log.counts(); }

  private:
    ConsoleLog& m_log;
    std::vector<ConsoleLine> m_lines;
    std::size_t m_revision = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_CONSOLE_PANEL_HPP
