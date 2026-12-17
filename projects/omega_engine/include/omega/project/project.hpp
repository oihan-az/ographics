#ifndef OMEGA_PROJECT_HPP
#define OMEGA_PROJECT_HPP

#include <omega/project/project_desc.hpp>

namespace omega
{

class Project
{
  public:
    const ProjectDesc& desc() const;
    const std::filesystem::path& manifest_path() const;

    std::filesystem::path root_directory() const;
    std::filesystem::path assets_directory() const;
    std::filesystem::path scenes_directory() const;
    std::filesystem::path resolve_scene_path(const std::filesystem::path& relative) const;
    std::filesystem::path settings_directory() const;
    std::filesystem::path cache_directory() const;
    std::filesystem::path editor_directory() const;

  private:
    friend class ProjectSystem;

    Project(std::filesystem::path manifest_path, ProjectDesc desc);

    std::filesystem::path m_manifest_path;
    ProjectDesc m_desc;
};

} // namespace omega

#endif // OMEGA_PROJECT_HPP
