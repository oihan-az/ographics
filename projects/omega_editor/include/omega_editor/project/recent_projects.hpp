#ifndef OMEGA_EDITOR_RECENT_PROJECTS_HPP
#define OMEGA_EDITOR_RECENT_PROJECTS_HPP

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace omega
{

class Project;

} // namespace omega

namespace omega_editor
{

struct RecentProject
{
    std::string id;
    std::string name;
    std::filesystem::path manifest_path;
    std::chrono::sys_seconds last_opened;
    bool pinned = false;
};

class RecentProjects
{
  public:
    static constexpr size_t max_unpinned_projects = 20;

    void load(const std::filesystem::path& file);
    void save(const std::filesystem::path& file) const;

    // Record a project only after it has been opened successfully
    void record_opened(const omega::Project& project);

    bool set_pinned(const std::filesystem::path& manifest_path, bool pinned);
    bool remove(const std::filesystem::path& manifest_path);

    // Entries remain ordered by most recent successful open, regardless of pinning
    const std::vector<RecentProject>& entries() const;
    const RecentProject* last_opened() const;

  private:
    void trim();

    std::vector<RecentProject> m_entries;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RECENT_PROJECTS_HPP
