#include <omega_editor/project/project_modules.hpp>

#include <array>
#include <iostream>
#include <stdexcept>

namespace
{

void register_test_module(omega::ComponentSerializationRegistry&, omega::AssetSerializationRegistry&,
                          omega::GraphicsSystem&)
{
}

void require_rejected(const omega::ProjectRuntimeConfig& config, std::span<const omega_editor::EditorModule> catalog)
{
    try
    {
        omega_editor::resolve_project_modules(config, catalog);
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Invalid project runtime configuration was accepted");
}

} // namespace

int main()
{
    try
    {
        constexpr std::string_view pipelines[] = {"test.pipeline"};
        const std::array catalog{
            omega_editor::EditorModule{.runtime = {"test.module", register_test_module}, .pipelines = pipelines},
            omega_editor::EditorModule{.runtime = {"test.other", register_test_module}},
        };

        if (!omega_editor::resolve_project_modules({}, catalog).empty())
            throw std::runtime_error("Empty project activated a module");

        const auto selected =
            omega_editor::resolve_project_modules({{"test.other", "test.module"}, "test.pipeline"}, catalog);
        if (selected.size() != 2 || selected[0].runtime.id != "test.other" || selected[1].runtime.id != "test.module")
            throw std::runtime_error("Module selection order changed");

        constexpr std::string_view depends_on_other[] = {"test.other"};
        constexpr std::string_view depends_on_module[] = {"test.module"};
        auto with_dependencies = catalog;
        with_dependencies[0].dependencies = depends_on_other;
        const auto closure =
            omega_editor::resolve_project_modules({{"test.module", "test.other"}, "test.pipeline"}, with_dependencies);
        if (closure.size() != 2 || closure[0].runtime.id != "test.other" || closure[1].runtime.id != "test.module")
            throw std::runtime_error("Dependencies were duplicated or registered out of order");

        auto cyclic = with_dependencies;
        cyclic[1].dependencies = depends_on_module;
        require_rejected({{"test.module"}, {}}, cyclic);
        require_rejected({{"test.module"}, {}}, std::span(with_dependencies).first(1));

        require_rejected({{"missing.module"}, {}}, catalog);
        require_rejected({{"test.other"}, "test.pipeline"}, catalog);
        require_rejected({{"test.module"}, "unlit"}, catalog);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
