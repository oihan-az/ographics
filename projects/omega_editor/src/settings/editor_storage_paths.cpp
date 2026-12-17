#include <omega_editor/settings/editor_storage_paths.hpp>

#include <oplatform/user_directories.hpp>

namespace omega_editor
{

std::filesystem::path EditorStoragePaths::settings_file() const
{
    return directory / "EditorSettings.json";
}

std::filesystem::path EditorStoragePaths::recent_projects_file() const
{
    return directory / "RecentProjects.json";
}

EditorStoragePaths default_editor_storage_paths()
{
    return {oplatform::user_config_directory() / "Omega"};
}

} // namespace omega_editor
