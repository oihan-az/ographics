#include <omega/core/filesystem/path.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega
{

namespace
{

char ascii_upper(char value)
{
    if (value >= 'a' && value <= 'z')
        return static_cast<char>(value - 'a' + 'A');

    return value;
}

bool is_reserved_name(std::string_view name)
{
    std::string stem(name.substr(0, name.find('.')));
    while (!stem.empty() && stem.back() == ' ')
        stem.pop_back();

    std::transform(stem.begin(), stem.end(), stem.begin(), ascii_upper);

    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" || stem == "CONIN$" || stem == "CONOUT$")
        return true;

    if (!stem.starts_with("COM") && !stem.starts_with("LPT"))
        return false;

    const std::string_view suffix = std::string_view(stem).substr(3);
    return (suffix.size() == 1 && suffix[0] >= '1' && suffix[0] <= '9') || suffix == "\xC2\xB9" ||
           suffix == "\xC2\xB2" || suffix == "\xC2\xB3";
}

} // namespace

std::filesystem::path path_from_utf8(std::string_view value)
{
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

std::string path_to_utf8(const std::filesystem::path& path)
{
    const auto value = path.generic_u8string();
    return std::string(value.begin(), value.end());
}

std::filesystem::path require_absolute_path(const std::filesystem::path& path)
{
    if (!path.is_absolute() ||
        path.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
    {
        throw std::invalid_argument("Expected an absolute path");
    }

    return path.lexically_normal();
}

void validate_portable_filename(std::string_view name)
{
    if (name.empty() || name == "." || name == ".." || name.front() == ' ' || name.back() == ' ' ||
        name.back() == '.' || name.find_first_of("<>:\"/\\|?*") != std::string_view::npos || is_reserved_name(name))
    {
        throw std::invalid_argument("Invalid portable filename");
    }

    for (const unsigned char value : name)
    {
        if (value < 32 || value == 127)
            throw std::invalid_argument("Invalid control character in filename");
    }
}

} // namespace omega
