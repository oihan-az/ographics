#include "windows_taskbar.hpp"
#include "resource.h"

#include <omega/core/filesystem/path.hpp>
#include <omega_editor/project/recent_projects.hpp>

#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)
#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <propkey.h>
#include <propvarutil.h>
#include <wrl/client.h>

#include <oplatform/backends/glfw/glfw_access.hpp>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <array>
#include <memory>
#include <string_view>
#include <vector>

namespace omega_editor
{

namespace
{

using Microsoft::WRL::ComPtr;

constexpr std::wstring_view project_option = L"--project";

std::vector<std::wstring> removed_arguments(IObjectArray& removed)
{
    std::vector<std::wstring> arguments;
    UINT count = 0;
    removed.GetCount(&count);
    std::vector<wchar_t> buffer(32768);
    for (UINT i = 0; i < count; ++i)
    {
        ComPtr<IShellLinkW> link;
        if (SUCCEEDED(removed.GetAt(i, IID_PPV_ARGS(link.GetAddressOf()))) &&
            SUCCEEDED(link->GetArguments(buffer.data(), static_cast<int>(buffer.size()))))
            arguments.emplace_back(buffer.data());
    }
    return arguments;
}

ComPtr<IShellLinkW> project_link(const std::filesystem::path& executable, const RecentProject& project,
                                 const std::wstring& arguments)
{
    ComPtr<IShellLinkW> link;
    const auto working_directory = executable.parent_path();
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(link.GetAddressOf()))) ||
        FAILED(link->SetPath(executable.c_str())) || FAILED(link->SetArguments(arguments.c_str())) ||
        FAILED(link->SetWorkingDirectory(working_directory.c_str())) ||
        FAILED(link->SetIconLocation(executable.c_str(), 0)))
        return {};

    ComPtr<IPropertyStore> properties;
    if (FAILED(link.As(&properties)))
        return {};
    const auto title = project.name.empty() ? project.manifest_path.stem() : omega::path_from_utf8(project.name);
    PROPVARIANT value{};
    if (FAILED(InitPropVariantFromString(title.c_str(), &value)))
        return {};
    const HRESULT result = properties->SetValue(PKEY_Title, value);
    PropVariantClear(&value);
    if (FAILED(result) || FAILED(properties->Commit()))
        return {};
    return link;
}

void publish_jump_list(const std::filesystem::path& executable, const RecentProjects& projects)
{
    ComPtr<ICustomDestinationList> list;
    ComPtr<IObjectCollection> links;
    if (FAILED(CoCreateInstance(CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(list.GetAddressOf()))) ||
        FAILED(CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(links.GetAddressOf()))))
        return;

    UINT slots = 0;
    ComPtr<IObjectArray> removed;
    if (FAILED(list->BeginList(&slots, IID_PPV_ARGS(removed.GetAddressOf()))))
        return;

    try
    {
        const auto excluded = removed_arguments(*removed.Get());
        UINT added = 0;
        for (const auto& project : projects.entries())
        {
            if (added >= slots)
                break;
            std::error_code error;
            const auto manifest = std::filesystem::absolute(project.manifest_path, error);
            if (error || !std::filesystem::is_regular_file(manifest, error))
                continue;

            const auto arguments = std::wstring(project_option) + L" \"" + manifest.native() + L"\"";
            bool removed_by_user = false;
            for (const auto& entry : excluded)
            {
                if (CompareStringOrdinal(entry.c_str(), -1, arguments.c_str(), -1, TRUE) == CSTR_EQUAL)
                {
                    removed_by_user = true;
                    break;
                }
            }
            if (removed_by_user)
                continue;

            const auto link = project_link(executable, project, arguments);
            if (link && SUCCEEDED(links->AddObject(link.Get())))
                ++added;
        }

        if (added != 0 && FAILED(list->AppendCategory(L"Recent Projects", links.Get())))
        {
            list->AbortList();
            return;
        }
        if (FAILED(list->CommitList()))
            list->AbortList();
    }
    catch (...)
    {
        list->AbortList();
        throw;
    }
}

} // namespace

std::optional<std::filesystem::path> windows_project_argument()
{
    int count = 0;
    const std::unique_ptr<wchar_t*, decltype(&LocalFree)> arguments(CommandLineToArgvW(GetCommandLineW(), &count),
                                                                    LocalFree);
    if (arguments && count == 3 && arguments.get()[1] == project_option)
        return std::filesystem::path(arguments.get()[2]);
    return std::nullopt;
}

void set_windows_editor_icon(const oplatform::Window& window)
{
    const HWND handle = glfwGetWin32Window(oplatform::glfw::GLFWAccess::window_handle(window));
    const auto module = GetModuleHandleW(nullptr);
    for (const auto [kind, width, height] :
         {std::array{ICON_BIG, SM_CXICON, SM_CYICON}, std::array{ICON_SMALL, SM_CXSMICON, SM_CYSMICON}})
    {
        const auto icon = LoadImageW(module, MAKEINTRESOURCEW(IDI_OMEGA_EDITOR), IMAGE_ICON, GetSystemMetrics(width),
                                     GetSystemMetrics(height), LR_SHARED);
        if (icon)
            SendMessageW(handle, WM_SETICON, kind, reinterpret_cast<LPARAM>(icon));
    }
}

void update_windows_jump_list(const RecentProjects& projects)
{
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(initialized) && initialized != RPC_E_CHANGED_MODE)
        return;

    try
    {
        std::vector<wchar_t> executable(32768);
        const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
        if (length != 0 && length < executable.size())
            publish_jump_list(executable.data(), projects);
    }
    catch (...)
    {
        // Shell integration is optional and must not interrupt editor startup or project saves
    }

    if (SUCCEEDED(initialized))
        CoUninitialize();
}

} // namespace omega_editor
