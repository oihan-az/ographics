#ifndef OMEGA_EDITOR_PROJECT_MENU_REQUEST_HPP
#define OMEGA_EDITOR_PROJECT_MENU_REQUEST_HPP

#include <filesystem>

namespace omega_editor
{

enum class ProjectMenuAction
{
    NewProject,
    OpenProject,
    OpenRecentProject,
    Settings,
    ReturnToLauncher
};

struct ProjectMenuRequest
{
    ProjectMenuAction action;
    std::filesystem::path manifest_path;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_PROJECT_MENU_REQUEST_HPP
