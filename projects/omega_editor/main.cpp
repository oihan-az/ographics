#include <omega_editor/editor_application.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <optional>

int main()
{
    try
    {
        std::optional<omega_editor::EditorSessionRequest> next_session;

        do
        {
            // Destroy the previous engine and editor session before opening another
            omega_editor::EditorApplication application;
            next_session = application.run(next_session);
        } while (next_session);

        return EXIT_SUCCESS;
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Omega Editor failed: " << exception.what() << '\n';

        return EXIT_FAILURE;
    }
}
