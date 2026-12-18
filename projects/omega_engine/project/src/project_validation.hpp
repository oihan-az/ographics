#ifndef OMEGA_PROJECT_VALIDATION_HPP
#define OMEGA_PROJECT_VALIDATION_HPP

#include <filesystem>
#include <optional>

namespace omega::project_detail
{

void validate_startup_scene(const std::optional<std::filesystem::path>& scene);
void validate_manifest_path(const std::filesystem::path& manifest_path);

} // namespace omega::project_detail

#endif // OMEGA_PROJECT_VALIDATION_HPP
