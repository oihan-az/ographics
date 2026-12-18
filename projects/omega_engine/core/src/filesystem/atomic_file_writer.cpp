#include <omega/core/filesystem/atomic_file_writer.hpp>

#include <stdexcept>

namespace omega
{

namespace
{

void validate_destination(const std::filesystem::path& file)
{
    if (file.empty() || file.filename().empty() ||
        file.native().find(std::filesystem::path::value_type{}) != std::filesystem::path::string_type::npos)
    {
        throw std::invalid_argument("Invalid atomic file destination");
    }

    const auto status = std::filesystem::symlink_status(file);
    if (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status))
        throw std::runtime_error("Atomic file destination is not a regular file");
}

std::filesystem::path prepare_destination(const std::filesystem::path& file)
{
    validate_destination(file);
    return std::filesystem::absolute(file);
}

} // namespace

AtomicFileWriter::AtomicFileWriter(const std::filesystem::path& destination)
    : m_destination(prepare_destination(destination)),
      m_staging(m_destination.parent_path()),
      m_temporary_path(m_staging.path() / "data"),
      m_output(m_temporary_path, std::ios::binary | std::ios::trunc)
{
    m_output.exceptions(std::ios::badbit | std::ios::failbit);
}

std::ostream& AtomicFileWriter::stream()
{
    if (m_committed)
        throw std::logic_error("Atomic file write already committed");

    return m_output;
}

void AtomicFileWriter::commit()
{
    if (m_committed)
        throw std::logic_error("Atomic file write already committed");

    if (!m_output)
        throw std::runtime_error("Cannot commit an unsuccessful file write");

    m_output.close();
    if (!m_output)
        throw std::runtime_error("Could not finish atomic file write");

    // Recheck the destination in case it changed during the write
    validate_destination(m_destination);
    std::filesystem::rename(m_temporary_path, m_destination);

    m_committed = true;
}

} // namespace omega
