#include <omega_editor/editor_application.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
    try
    {
        omega_editor::EditorApplication application;

        return application.run();
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Omega Editor initialization failed: " << exception.what() << '\n';

        return EXIT_FAILURE;
    }
}
