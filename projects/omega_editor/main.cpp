#include <omega_editor/editor_application.hpp>
#include <omega_pbr_editor/pbr_editor_module.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <optional>
#include <string_view>

int main(int argc, char** argv)
{
    const bool use_pbr = argc < 2 || std::string_view(argv[1]) != "--no-pbr";
    const auto module = use_pbr ? omega_editor::pbr_editor_module() : omega_editor::EditorModule{};

    try
    {
        std::optional<omega_editor::EditorSessionRequest> next_session;

        do
        {
            // Destroy the previous engine and editor session before opening another
            omega_editor::EditorApplication application(module);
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
