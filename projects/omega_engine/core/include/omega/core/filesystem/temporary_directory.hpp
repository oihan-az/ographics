#ifndef OMEGA_CORE_TEMPORARY_DIRECTORY_HPP
#define OMEGA_CORE_TEMPORARY_DIRECTORY_HPP

#include <filesystem>

namespace omega
{

class TemporaryDirectory
{
  public:
    explicit TemporaryDirectory(const std::filesystem::path& parent = std::filesystem::temp_directory_path());
    ~TemporaryDirectory();

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const std::filesystem::path& path() const;

  private:
    std::filesystem::path m_path;
};

} // namespace omega

#endif // OMEGA_CORE_TEMPORARY_DIRECTORY_HPP
