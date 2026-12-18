#ifndef OMEGA_PROJECT_DESC_HPP
#define OMEGA_PROJECT_DESC_HPP

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace omega
{

struct ProjectRuntimeConfig
{
    std::vector<std::string> modules;
    std::optional<std::string> default_pipeline;

    bool operator==(const ProjectRuntimeConfig&) const = default;
};

struct ProjectCreateDesc
{
    std::string name;
    std::filesystem::path location; // Parent directory of the new project
    std::optional<std::string> initial_scene_template = std::nullopt;
    std::optional<ProjectRuntimeConfig> runtime;
};

struct ProjectDesc
{
    std::string id;
    std::string name;
    std::optional<std::filesystem::path> startup_scene;
    std::optional<std::string> initial_scene_template = std::nullopt;
    std::optional<ProjectRuntimeConfig> runtime;
};

} // namespace omega

#endif // OMEGA_PROJECT_DESC_HPP
