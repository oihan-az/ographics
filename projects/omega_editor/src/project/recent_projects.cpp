#include <omega_editor/project/recent_projects.hpp>

#include <omega/project/project.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr size_t max_file_size = 1024 * 1024;

std::filesystem::path project_path(const std::filesystem::path& path)
{
    const auto normalized = omega::require_absolute_path(path);
    if (normalized.extension() != ".omega")
        throw std::invalid_argument("Expected an .omega project manifest");

    return normalized;
}

auto find_project(std::vector<RecentProject>& projects, const std::filesystem::path& path)
{
    return std::find_if(projects.begin(), projects.end(),
                        [&path](const RecentProject& project) { return project.manifest_path == path; });
}

std::chrono::sys_seconds parse_timestamp(const nlohmann::json& value)
{
    if (!value.is_number_integer() ||
        (value.is_number_unsigned() &&
         value.get<uint64_t>() > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())))
    {
        throw std::runtime_error("Invalid recent project timestamp");
    }

    return std::chrono::sys_seconds{std::chrono::seconds(value.get<int64_t>())};
}

} // namespace

void RecentProjects::load(const std::filesystem::path& file)
{
    const auto target = omega::require_absolute_path(file);
    const auto status = std::filesystem::symlink_status(target);

    if (status.type() == std::filesystem::file_type::not_found)
    {
        m_entries.clear();
        return;
    }

    if (!std::filesystem::is_regular_file(status))
        throw std::runtime_error("Recent projects file is not a regular file");

    const auto contents = omega::read_text_file(target, max_file_size);

    std::vector<RecentProject> entries;

    try
    {
        const auto document = nlohmann::json::parse(contents);
        const auto& version = document.at("format_version");
        if (!version.is_number_integer() || version != format_version)
            throw std::runtime_error("Unsupported recent projects format version");

        const auto& projects = document.at("projects");
        if (!projects.is_array())
            throw std::runtime_error("Recent projects must be an array");

        entries.reserve(projects.size());

        for (const auto& value : projects)
        {
            const auto path = omega::path_from_utf8(value.at("manifest_path").get<std::string>());

            RecentProject entry{
                .id = value.at("id").get<std::string>(),
                .name = value.at("name").get<std::string>(),
                .manifest_path = project_path(path),
                .last_opened = parse_timestamp(value.at("last_opened")),
                .pinned = value.at("pinned").get<bool>(),
            };

            if (entry.id.empty() || entry.name.empty())
                throw std::runtime_error("Recent project identity or name is empty");

            if (find_project(entries, entry.manifest_path) != entries.end())
                throw std::runtime_error("Duplicate recent project manifest path");

            entries.push_back(std::move(entry));
        }
    }
    catch (const nlohmann::json::exception& error)
    {
        throw std::runtime_error(std::string("Invalid recent projects: ") + error.what());
    }

    // Only replace the current registry after the entire file has been validated
    m_entries = std::move(entries);
    trim();
}

void RecentProjects::save(const std::filesystem::path& file) const
{
    auto projects = nlohmann::json::array();

    for (const auto& entry : m_entries)
    {
        projects.push_back({
            {"id", entry.id},
            {"name", entry.name},
            {"manifest_path", omega::path_to_utf8(entry.manifest_path)},
            {"last_opened", entry.last_opened.time_since_epoch().count()},
            {"pinned", entry.pinned},
        });
    }

    const nlohmann::json document = {
        {"format_version", format_version},
        {"projects", std::move(projects)},
    };

    const auto target = omega::require_absolute_path(file);
    const std::string contents = document.dump(4) + '\n';

    if (contents.size() > max_file_size)
        throw std::runtime_error("Recent projects file exceeds the supported size");

    std::filesystem::create_directories(target.parent_path());

    omega::AtomicFileWriter writer(target);
    writer.stream() << contents;
    writer.commit();
}

void RecentProjects::record_opened(const omega::Project& project)
{
    RecentProject entry{
        .id = project.desc().id,
        .name = project.desc().name,
        .manifest_path = project_path(project.manifest_path()),
        .last_opened = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()),
    };

    const auto existing = find_project(m_entries, entry.manifest_path);
    if (existing != m_entries.end())
    {
        entry.pinned = existing->pinned;
        m_entries.erase(existing);
    }

    // Order reflects actual successful opens, even for equal timestamps or clock changes
    m_entries.insert(m_entries.begin(), std::move(entry));
    trim();
}

bool RecentProjects::set_pinned(const std::filesystem::path& manifest_path, bool pinned)
{
    const auto iterator = find_project(m_entries, project_path(manifest_path));
    if (iterator == m_entries.end())
        return false;

    iterator->pinned = pinned;
    trim();

    return true;
}

bool RecentProjects::remove(const std::filesystem::path& manifest_path)
{
    const auto iterator = find_project(m_entries, project_path(manifest_path));
    if (iterator == m_entries.end())
        return false;

    m_entries.erase(iterator);

    return true;
}

const std::vector<RecentProject>& RecentProjects::entries() const
{
    return m_entries;
}

const RecentProject* RecentProjects::last_opened() const
{
    return m_entries.empty() ? nullptr : &m_entries.front();
}

void RecentProjects::trim()
{
    size_t unpinned_count = 0;

    std::erase_if(m_entries, [&unpinned_count](const RecentProject& entry)
                  { return !entry.pinned && ++unpinned_count > max_unpinned_projects; });
}

} // namespace omega_editor
