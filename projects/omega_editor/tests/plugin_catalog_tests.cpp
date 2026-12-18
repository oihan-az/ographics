#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_editor/project/plugin_catalog.hpp>

#include <fstream>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    try
    {
        namespace fs = std::filesystem;
        if (argc != 2)
            throw std::invalid_argument("Expected the fixture binary");

        omega::TemporaryDirectory temporary(fs::temp_directory_path());
        const auto packages = temporary.path() / "modules";
        if (!omega_editor::PluginCatalog(packages).modules().empty())
            throw std::runtime_error("Missing modules directory produced a module");

        const fs::path fixture(argv[1]);
        for (const auto* directory : {"first", "second", "no-manifest"})
        {
            const auto package = packages / directory;
            fs::create_directories(package);
            fs::copy_file(fixture, package / fixture.filename());
            if (std::string_view(directory) != "no-manifest")
                std::ofstream(package / "module.omega-plugin.json")
                    << nlohmann::json{{"binary", fixture.filename().string()}};
        }

        fs::create_directories(packages / "invalid");
        std::ofstream(packages / "invalid" / "module.omega-plugin.json") << "{\"binary\": \"../missing.dll\"}";

        const omega_editor::PluginCatalog catalog(packages);
        if (catalog.modules().size() != 1 || catalog.modules().front().runtime.id != "fixture.discovered")
            throw std::runtime_error("Expected one discovered module with a unique ID");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
