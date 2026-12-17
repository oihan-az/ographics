#include <oplatform/file_dialog.hpp>

#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // !defined(WIN32_LEAN_AND_MEAN)

// clang-format off
#include <Windows.h>
#include <ShObjIdl.h>
#include <ShlObj.h>
#include <wrl/client.h>
// clang-format on

#define GLFW_EXPOSE_NATIVE_WIN32
#include <oplatform/backends/glfw/glfw_access.hpp>
#include <GLFW/glfw3native.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace oplatform
{

namespace
{

void check(HRESULT result, const char* message)
{
    if (FAILED(result))
        throw std::runtime_error(std::string(message) + " (HRESULT " + std::to_string(result) + ")");
}

class ComApartment
{
  public:
    ComApartment()
    {
        check(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE), "Could not initialize COM");
    }

    ~ComApartment() { CoUninitialize(); }

    ComApartment(const ComApartment&) = delete;
    ComApartment& operator=(const ComApartment&) = delete;
};

std::wstring wide_text(std::string_view text)
{
    if (text.empty())
        return {};

    if (text.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
        throw std::invalid_argument("File dialog text is too long");

    const int size = static_cast<int>(text.size());
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0);
    if (count == 0)
        throw std::invalid_argument("Invalid UTF-8 file dialog text");

    std::wstring result(static_cast<size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, result.data(), count) != count)
        throw std::runtime_error("Could not convert file dialog text");

    return result;
}

} // namespace

bool file_dialogs_supported()
{
    return true;
}

std::optional<std::filesystem::path> show_file_dialog(const Window& owner, const FileDialogDesc& desc)
{
    const ComApartment apartment;

    Microsoft::WRL::ComPtr<IFileOpenDialog> dialog;
    check(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(dialog.GetAddressOf())),
          "Could not create file dialog");

    FILEOPENDIALOGOPTIONS options{};
    check(dialog->GetOptions(&options), "Could not get file dialog options");

    options |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR;

    if (desc.mode == FileDialogMode::SelectDirectory)
    {
        options &= ~FOS_FILEMUSTEXIST;
        options |= FOS_PICKFOLDERS;
    }
    else
    {
        options |= FOS_FILEMUSTEXIST;
    }

    check(dialog->SetOptions(options), "Could not set file dialog options");

    if (!desc.title.empty())
        check(dialog->SetTitle(wide_text(desc.title).c_str()), "Could not set file dialog title");

    std::vector<std::wstring> filter_names;
    std::vector<std::wstring> filter_patterns;
    std::vector<COMDLG_FILTERSPEC> filter_specs;

    if (desc.mode == FileDialogMode::OpenFile && !desc.filters.empty())
    {
        if (desc.filters.size() > std::numeric_limits<UINT>::max())
            throw std::invalid_argument("Too many file dialog filters");

        filter_names.reserve(desc.filters.size());
        filter_patterns.reserve(desc.filters.size());
        filter_specs.reserve(desc.filters.size());

        for (const auto& filter : desc.filters)
        {
            filter_names.push_back(wide_text(filter.name));
            filter_patterns.push_back(wide_text(filter.pattern));
        }

        for (size_t i = 0; i < desc.filters.size(); ++i)
            filter_specs.push_back({filter_names[i].c_str(), filter_patterns[i].c_str()});

        check(dialog->SetFileTypes(static_cast<UINT>(filter_specs.size()), filter_specs.data()),
              "Could not set file dialog filters");
    }

    std::error_code error;
    if (std::filesystem::is_directory(desc.initial_directory, error))
    {
        Microsoft::WRL::ComPtr<IShellItem> folder;
        if (SUCCEEDED(SHCreateItemFromParsingName(desc.initial_directory.c_str(), nullptr,
                                                  IID_PPV_ARGS(folder.GetAddressOf()))))
        {
            dialog->SetFolder(folder.Get());
        }
    }

    const HWND window = glfwGetWin32Window(glfw::GLFWAccess::window_handle(owner));
    const HRESULT result = dialog->Show(window);
    if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED))
        return std::nullopt;

    check(result, "Could not show file dialog");

    Microsoft::WRL::ComPtr<IShellItem> item;
    check(dialog->GetResult(item.GetAddressOf()), "Could not get file dialog result");

    PWSTR value = nullptr;
    check(item->GetDisplayName(SIGDN_FILESYSPATH, &value), "Could not get selected path");

    const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> path(value, &CoTaskMemFree);
    return std::filesystem::path(path.get());
}

} // namespace oplatform
