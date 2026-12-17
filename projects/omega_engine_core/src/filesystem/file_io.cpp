#include <omega/core/filesystem/file_io.hpp>

#include <array>
#include <fstream>
#include <stdexcept>

namespace omega
{

std::string read_text_file(const std::filesystem::path& file, size_t max_bytes)
{
    if (file.empty() ||
        file.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
    {
        throw std::invalid_argument("Invalid text file path");
    }

    if (!std::filesystem::is_regular_file(file))
        throw std::runtime_error("Text file does not exist or is not a regular file");

    if (std::filesystem::file_size(file) > max_bytes)
        throw std::runtime_error("Text file exceeds the supported size");

    std::ifstream input(file, std::ios::binary);
    if (!input)
        throw std::runtime_error("Could not open text file");

    std::string contents;
    std::array<char, 4096> buffer{};

    while (input)
    {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto count = static_cast<size_t>(input.gcount());

        if (count > max_bytes - contents.size())
            throw std::runtime_error("Text file exceeds the supported size");

        contents.append(buffer.data(), count);
    }

    if (input.bad() || !input.eof())
        throw std::runtime_error("Could not read text file");

    return contents;
}

} // namespace omega
