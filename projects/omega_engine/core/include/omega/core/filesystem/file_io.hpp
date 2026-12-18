#ifndef OMEGA_CORE_FILE_IO_HPP
#define OMEGA_CORE_FILE_IO_HPP

#include <cstddef>
#include <filesystem>
#include <string>

namespace omega
{

// Read a regular file as bytes without exceeding the caller's size limit
std::string read_text_file(const std::filesystem::path& file, size_t max_bytes);

} // namespace omega

#endif // OMEGA_CORE_FILE_IO_HPP
