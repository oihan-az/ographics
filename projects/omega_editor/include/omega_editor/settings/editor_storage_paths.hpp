#ifndef OMEGA_EDITOR_STORAGE_PATHS_HPP
#define OMEGA_EDITOR_STORAGE_PATHS_HPP

#include <filesystem>

namespace omega_editor
{

struct EditorStoragePaths
{
    std::filesystem::path directory;

    std::filesystem::path settings_file() const;
    std::filesystem::path recent_projects_file() const;
};

EditorStoragePaths default_editor_storage_paths();

} // namespace omega_editor

#endif // OMEGA_EDITOR_STORAGE_PATHS_HPP
