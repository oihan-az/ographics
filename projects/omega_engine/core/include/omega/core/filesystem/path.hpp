#ifndef OMEGA_CORE_FILESYSTEM_PATH_HPP
#define OMEGA_CORE_FILESYSTEM_PATH_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace omega
{

std::filesystem::path path_from_utf8(std::string_view value);
std::string path_to_utf8(const std::filesystem::path& path);

// Require an already absolute path and remove lexical redundancies
std::filesystem::path require_absolute_path(const std::filesystem::path& path);

// Reject path separators, reserved device names, and non-portable filename characters
void validate_portable_filename(std::string_view name);

} // namespace omega

#endif // OMEGA_CORE_FILESYSTEM_PATH_HPP
