#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/uuid.hpp>

#include <cstdint>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace omega
{

TemporaryDirectory::TemporaryDirectory(const std::filesystem::path& parent)
{
    if (parent.empty() ||
        parent.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos ||
        !std::filesystem::is_directory(parent))
    {
        throw std::invalid_argument("Temporary directory parent must be an existing directory");
    }

    const auto directory = std::filesystem::absolute(parent);

    for (uint32_t i = 0; i < 16; ++i)
    {
        auto path = directory / (".omega-temp-" + generate_uuid());

        if (std::filesystem::create_directory(path))
        {
            m_path = std::move(path);
            return;
        }
    }

    throw std::runtime_error("Could not create temporary directory");
}

TemporaryDirectory::~TemporaryDirectory()
{
    std::error_code error;
    std::filesystem::remove_all(m_path, error);
}

const std::filesystem::path& TemporaryDirectory::path() const
{
    return m_path;
}

} // namespace omega
