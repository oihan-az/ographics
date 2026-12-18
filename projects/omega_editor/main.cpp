#include <omega_editor/editor_application.hpp>
#include <omega_editor/project/plugin_catalog.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <optional>

int main(int, char** argv)
{
    try
    {
        const omega_editor::PluginCatalog plugins(omega_editor::executable_directory(argv[0]) / "modules");
        std::optional<omega_editor::EditorSessionRequest> next_session;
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
