#ifndef OMEGA_PROJECT_SYSTEM_HPP
#define OMEGA_PROJECT_SYSTEM_HPP

#include <omega_project/project.hpp>

#include <optional>

namespace omega
{

class ProjectSystem
{
  public:
    ProjectSystem() = default;
    ProjectSystem(const ProjectSystem&) = delete;
    ProjectSystem& operator=(const ProjectSystem&) = delete;

    // Metadata only; scene and asset teardown belong to the caller
    const Project& create(const ProjectCreateDesc& desc);
    const Project& open(const std::filesystem::path& manifest_path);

    void save() const;
    void save_runtime_configuration(ProjectRuntimeConfig config);
    void save_asset_budget(nlohmann::json budget);
    void save_pipeline_configuration(std::string id, nlohmann::json configuration);
    void close() noexcept; // Does not save pending changes

    // A project-relative path in Scenes; the referenced file need not exist yet
    void set_startup_scene(std::optional<std::filesystem::path> scene);

    bool has_active_project() const;
    const Project* active_project() const;

  private:
    void require_closed() const;
    Project& require_active();
    const Project& require_active() const;

    std::optional<Project> m_active_project;
};

} // namespace omega

#endif // OMEGA_PROJECT_SYSTEM_HPP
