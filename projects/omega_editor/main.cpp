#include <omega_editor/console/console_log.hpp>
#include <omega_editor/editor_application.hpp>
#include <omega_editor/project/plugin_catalog.hpp>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>

#ifdef _WIN32
#include "windows_taskbar.hpp"

#include <windows.h>
#endif // _WIN32

namespace
{

int run_editor(const char* executable)
{
    try
    {
        omega_editor::ConsoleLog log;
        const auto executable_dir = omega_editor::executable_directory(executable);
        std::optional<omega_editor::EditorSessionRequest> next_session;
#ifdef _WIN32
        if (const auto project = omega_editor::windows_project_argument())
            next_session = omega_editor::EditorSessionRequest{std::filesystem::absolute(*project)};
#endif // _WIN32

        // Staged shaders are resolved relative to the editor executable
        std::filesystem::current_path(executable_dir);
        const omega_editor::PluginCatalog plugins(executable_dir / "modules");

        do
        {
            omega_editor::EditorApplication application(plugins.modules(), log);
            next_session = application.run(next_session);
        } while (next_session);

        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
#ifdef _WIN32
        MessageBoxA(nullptr, error.what(), "Omega Editor failed", MB_OK | MB_ICONERROR);
#else
        std::cerr << "Omega Editor failed: " << error.what() << '\n';
#endif // _WIN32
        return EXIT_FAILURE;
    }
}

} // namespace

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    return run_editor(nullptr);
}
#else
int main(int, char** argv)
{
    return run_editor(argv[0]);
}
#endif // _WIN32
