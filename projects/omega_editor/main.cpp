#include <omega_editor/editor_application.hpp>
#include <omega_editor/project/plugin_catalog.hpp>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>

#ifdef _WIN32
#include "windows_taskbar.hpp"
#endif // _WIN32

int main(int, char** argv)
{
    try
    {
        const auto executable_dir = omega_editor::executable_directory(argv[0]);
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
            omega_editor::EditorApplication application(plugins.modules());
            next_session = application.run(next_session);
        } while (next_session);

        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Omega Editor failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
