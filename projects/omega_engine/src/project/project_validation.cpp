#include "project_validation.hpp"

#include <omega/core/filesystem/path.hpp>

#include <stdexcept>

namespace omega::project_detail
{

void validate_startup_scene(const std::optional<std::filesystem::path>& scene)
{
    if (!scene)
        return;

    // Store project-relative paths; never persist the machine's absolute path
    if (scene->empty() || scene->has_root_path())
        throw std::invalid_argument("Startup scene must be relative to the project");

    auto iterator = scene->begin();
    if (*iterator != "Scenes")
        throw std::invalid_argument("Startup scene must be a file inside Scenes");

    if (++iterator == scene->end())
        throw std::invalid_argument("Startup scene must be a file inside Scenes");

    for (; iterator != scene->end(); ++iterator)
        validate_portable_filename(path_to_utf8(*iterator));
}

void validate_manifest_path(const std::filesystem::path& manifest_path)
{
    if (manifest_path.extension() != ".omega")
        throw std::invalid_argument("Expected an .omega project manifest");
}

} // namespace omega::project_detail
