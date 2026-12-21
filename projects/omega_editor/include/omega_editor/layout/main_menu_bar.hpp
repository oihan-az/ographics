#ifndef OMEGA_EDITOR_MAIN_MENU_BAR_HPP
#define OMEGA_EDITOR_MAIN_MENU_BAR_HPP

#include <omega_editor/layout/title_bar.hpp>
#include <omega_editor/project/project_menu_request.hpp>
#include <omega_editor/scene/scene_menu_action.hpp>
#include <omega_editor/project/recent_projects.hpp>

#include <optional>
#include <span>
#include <string_view>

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
    bool prefab_mode = false;
    bool editor_camera_selected = false;
    std::span<const RecentProject> recent_projects;
    std::filesystem::path active_project;
    std::string_view scene_name;
};

struct MainMenuBarResult
{
    MainMenuBarAction action = MainMenuBarAction::None;
    float height = 0.0f;
    std::optional<ProjectMenuRequest> project_request;
    std::optional<SceneMenuAction> scene_request;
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
