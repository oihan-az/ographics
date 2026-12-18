#ifndef OMEGA_CORE_ATOMIC_FILE_WRITER_HPP
#define OMEGA_CORE_ATOMIC_FILE_WRITER_HPP

#include <omega/core/filesystem/temporary_directory.hpp>

#include <filesystem>
#include <fstream>

namespace omega
{

// Stage a file beside its destination and replace it only after an explicit commit
// The parent directory must already exist
class AtomicFileWriter
{
  public:
    explicit AtomicFileWriter(const std::filesystem::path& destination);

    AtomicFileWriter(const AtomicFileWriter&) = delete;
    AtomicFileWriter& operator=(const AtomicFileWriter&) = delete;

    std::ostream& stream();
    void commit();

  private:
    std::filesystem::path m_destination;
    TemporaryDirectory m_staging;

    std::filesystem::path m_temporary_path;
    std::ofstream m_output;
    bool m_committed = false;
};

} // namespace omega

#endif // OMEGA_CORE_ATOMIC_FILE_WRITER_HPP
