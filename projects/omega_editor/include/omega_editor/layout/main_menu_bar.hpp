#ifndef OMEGA_EDITOR_MAIN_MENU_BAR_HPP
#define OMEGA_EDITOR_MAIN_MENU_BAR_HPP

#include <omega_editor/layout/title_bar.hpp>

namespace oplatform
{

class Window;

} // namespace oplatform

namespace omega_editor
{

enum class MainMenuBarAction
{
    None,
    InspectEditorCamera
};

struct MainMenuBarData
{
    bool editor_camera_selected = false;
};

struct MainMenuBarResult
{
    MainMenuBarAction action = MainMenuBarAction::None;
    float height = 0.0f;
};

class MainMenuBar
{
  public:
    MainMenuBarResult render(oplatform::Window& window, const MainMenuBarData& data) const;

  private:
    TitleBar m_title_bar;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MAIN_MENU_BAR_HPP
