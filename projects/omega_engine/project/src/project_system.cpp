#include <omega_project/project_system.hpp>
#include <omega_project/project_serializer.hpp>

#include <omega/core/filesystem/path.hpp>
#include <omega/core/uuid.hpp>

#include "project_validation.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace omega
{

const Project& ProjectSystem::create(const ProjectCreateDesc& desc)
{
    require_closed();
    validate_portable_filename(desc.name);

    if (desc.location.empty() || !std::filesystem::is_directory(desc.location))
        throw std::invalid_argument("Project location must be an existing directory");

    const auto directory_name = path_from_utf8(desc.name);
    const auto root = std::filesystem::canonical(desc.location) / directory_name;

    auto file_name = directory_name;
    file_name += ".omega";

    Project project(root / file_name, {.id = generate_uuid(),
                                       .name = desc.name,
                                       .startup_scene = {},
                                       .initial_scene_template = desc.initial_scene_template,
                                       .runtime = desc.runtime});

    const std::array directories{
        project.assets_directory(), project.assets_directory() / "Processed",
        project.scenes_directory(), project.settings_directory(),
        project.cache_directory(),  project.editor_directory(),
    };

    if (!std::filesystem::create_directory(root))
        throw std::runtime_error("Project directory already exists");

    size_t created_count = 0;
    try
    {
        for (const auto& directory : directories)
        {
            if (!std::filesystem::create_directory(directory))
                throw std::runtime_error("Could not create project directory structure");

            ++created_count;
        }

        ProjectSerializer::save(project.manifest_path(), project.desc());
    }
    catch (...)
    {
        // Only remove directories we created, and only while they are empty
        std::error_code error;
        while (created_count > 0)
            std::filesystem::remove(directories[--created_count], error);

        std::filesystem::remove(root, error);
        throw;
    }

    m_active_project = std::move(project);
    return *m_active_project;
}

const Project& ProjectSystem::open(const std::filesystem::path& manifest_path)
{
    require_closed();
    project_detail::validate_manifest_path(manifest_path);

    const auto path = std::filesystem::canonical(manifest_path);
    auto desc = ProjectSerializer::load(path);

    m_active_project = Project(path, std::move(desc));
    return *m_active_project;
}

void ProjectSystem::save() const
{
    const auto& project = require_active();
    ProjectSerializer::save(project.manifest_path(), project.desc());
}

void ProjectSystem::save_runtime_configuration(ProjectRuntimeConfig config)
{
    auto& project = require_active();
    auto desc = project.desc();
    desc.runtime = std::move(config);
    ProjectSerializer::save(project.manifest_path(), desc);
    project.m_desc = std::move(desc);
}

void ProjectSystem::save_asset_budget(nlohmann::json budget)
{
    auto& project = require_active();
    auto desc = project.desc();
    desc.asset_budget = std::move(budget);
    ProjectSerializer::save(project.manifest_path(), desc);
    project.m_desc = std::move(desc);
}

void ProjectSystem::save_pipeline_configuration(std::string id, nlohmann::json configuration)
{
    auto& project = require_active();
    auto desc = project.desc();
    desc.pipeline_configurations.insert_or_assign(std::move(id), std::move(configuration));
    ProjectSerializer::save(project.manifest_path(), desc);
    project.m_desc = std::move(desc);
}

void ProjectSystem::close() noexcept
{
    m_active_project.reset();
}

void ProjectSystem::set_startup_scene(std::optional<std::filesystem::path> scene)
{
    auto& project = require_active();

    project_detail::validate_startup_scene(scene);
    project.m_desc.startup_scene = std::move(scene);
}

bool ProjectSystem::has_active_project() const
{
    return m_active_project.has_value();
}

const Project* ProjectSystem::active_project() const
{
    return m_active_project ? &*m_active_project : nullptr;
}

void ProjectSystem::require_closed() const
{
    if (has_active_project())
        throw std::logic_error("Close the active project before opening or creating another project");
}

Project& ProjectSystem::require_active()
{
    if (!m_active_project)
        throw std::logic_error("No active project");

    return *m_active_project;
}

const Project& ProjectSystem::require_active() const
{
    if (!m_active_project)
        throw std::logic_error("No active project");

    return *m_active_project;
}

} // namespace omega
