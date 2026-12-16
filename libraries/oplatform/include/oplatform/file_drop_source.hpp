#ifndef OPLATFORM_FILE_DROP_SOURCE_HPP
#define OPLATFORM_FILE_DROP_SOURCE_HPP

#include <filesystem>
#include <memory>
#include <vector>

namespace oplatform
{

class Window;

struct FileDropEvent
{
    double x = 0.0;
    double y = 0.0;

    std::vector<std::filesystem::path> paths;
};

struct FileDropBatch
{
    std::vector<FileDropEvent> events;

    bool capture_failed = false;
};

class FileDropSource
{
  public:
    explicit FileDropSource(Window& window);

    ~FileDropSource();

    FileDropSource(const FileDropSource&) = delete;
    FileDropSource& operator=(const FileDropSource&) = delete;

    [[nodiscard]] FileDropBatch take_events();

  private:
    struct Impl;

    std::unique_ptr<Impl> m_impl;
};

} // namespace oplatform

#endif // OPLATFORM_FILE_DROP_SOURCE_HPP
