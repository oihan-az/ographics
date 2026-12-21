#ifndef OMEGA_EDITOR_WINDOWS_TASKBAR_HPP
#define OMEGA_EDITOR_WINDOWS_TASKBAR_HPP

#include <filesystem>
#include <optional>

namespace oplatform
{
class Window;
} // namespace oplatform

namespace omega_editor
{

class RecentProjects;

std::optional<std::filesystem::path> windows_project_argument();
void set_windows_editor_icon(const oplatform::Window& window);
void update_windows_jump_list(const RecentProjects& projects);

} // namespace omega_editor

#endif // OMEGA_EDITOR_WINDOWS_TASKBAR_HPP
