#include <oplatform/file_dialog.hpp>

#include <stdexcept>

namespace oplatform
{

bool file_dialogs_supported()
{
    return false;
}

std::optional<std::filesystem::path> show_file_dialog(const Window&, const FileDialogDesc&)
{
    throw std::runtime_error("Native file dialogs are not implemented for this platform");
}

} // namespace oplatform
