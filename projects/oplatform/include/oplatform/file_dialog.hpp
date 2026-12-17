#ifndef OPLATFORM_FILE_DIALOG_HPP
#define OPLATFORM_FILE_DIALOG_HPP

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace oplatform
{

class Window;

enum class FileDialogMode
{
    OpenFile,
    SelectDirectory
};

struct FileDialogFilter
{
    std::string name;
    std::string pattern;
};

struct FileDialogDesc
{
    FileDialogMode mode = FileDialogMode::OpenFile;
    std::string title;
    std::filesystem::path initial_directory;
    std::vector<FileDialogFilter> filters;
};

bool file_dialogs_supported();

// An empty result means the user cancelled the dialog
std::optional<std::filesystem::path> show_file_dialog(const Window& owner, const FileDialogDesc& desc);

} // namespace oplatform

#endif // OPLATFORM_FILE_DIALOG_HPP
