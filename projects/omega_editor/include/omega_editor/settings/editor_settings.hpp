#ifndef OMEGA_EDITOR_SETTINGS_HPP
#define OMEGA_EDITOR_SETTINGS_HPP

#include <filesystem>
#include <optional>

namespace omega_editor
{

enum class StartupMode
{
    ProjectLauncher,
    OpenLastProject
};

struct EditorSettings
{
    StartupMode startup_mode = StartupMode::ProjectLauncher;
    std::optional<std::filesystem::path> default_project_directory;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SETTINGS_HPP
