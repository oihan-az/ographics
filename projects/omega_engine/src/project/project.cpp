#include <omega/project/project.hpp>

#include "project_validation.hpp"

#include <stdexcept>

#include <utility>

namespace omega
{

Project::Project(std::filesystem::path manifest_path, ProjectDesc desc)
    : m_manifest_path(std::move(manifest_path)), m_desc(std::move(desc))
{
}

const ProjectDesc& Project::desc() const
{
    return m_desc;
}

const std::filesystem::path& Project::manifest_path() const
{
    return m_manifest_path;
}

std::filesystem::path Project::root_directory() const
{
    return m_manifest_path.parent_path();
}

std::filesystem::path Project::assets_directory() const
{
    return root_directory() / "Assets";
}

std::filesystem::path Project::scenes_directory() const
{
    return root_directory() / "Scenes";
}

std::filesystem::path Project::resolve_scene_path(const std::filesystem::path& relative) const
{
    project_detail::validate_startup_scene(relative);

    const auto root = std::filesystem::canonical(root_directory());
    const auto resolved = std::filesystem::weakly_canonical(root / relative);
    const auto local = resolved.lexically_relative(root);
    if (local.empty() || *local.begin() != "Scenes" || local == "Scenes")
        throw std::invalid_argument("Scene path resolves outside the project Scenes directory");

    // Reject aliases to another scene as well as symlinks outside the project
    if (resolved != (root / relative).lexically_normal())
        throw std::invalid_argument("Scene paths must not traverse symbolic links");

    return resolved;
}

std::filesystem::path Project::settings_directory() const
{
    return root_directory() / "Settings";
}

std::filesystem::path Project::cache_directory() const
{
    return root_directory() / "Cache";
}

std::filesystem::path Project::editor_directory() const
{
    return root_directory() / ".omega";
}

} // namespace omega
