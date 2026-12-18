#include <omega_editor/editor_application.hpp>
#include <omega_pbr_editor/pbr_editor_module.hpp>

#include <array>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <optional>
#include <string_view>

int main(int argc, char** argv)
{
    const bool use_pbr = argc < 2 || std::string_view(argv[1]) != "--no-pbr";
    const std::array catalog{omega_editor::pbr_editor_module()};
    omega::ProjectRuntimeConfig default_runtime;
    if (use_pbr)
    {
        default_runtime.modules.emplace_back(catalog.front().runtime.id);
        default_runtime.default_pipeline = catalog.front().pipelines.front();
    }

    try
    {
        std::optional<omega_editor::EditorSessionRequest> next_session;

        do
        {
            // Destroy the previous engine and editor session before opening another
            omega_editor::EditorApplication application(catalog, default_runtime);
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
