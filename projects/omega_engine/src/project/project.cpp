#include <omega/project/project.hpp>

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
