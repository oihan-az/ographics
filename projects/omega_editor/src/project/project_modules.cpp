#include <omega_editor/project/project_modules.hpp>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace omega_editor
{

namespace
{

void select_module(std::string_view id, std::span<const EditorModule> catalog, std::vector<EditorModule>& selected,
                   std::unordered_set<std::string_view>& visiting)
{
    if (std::ranges::any_of(selected, [id](const EditorModule& entry) { return entry.runtime.id == id; }))
        return;

    const auto module =
        std::ranges::find_if(catalog, [id](const EditorModule& entry) { return entry.runtime.id == id; });
    if (module == catalog.end())
        throw std::invalid_argument("Unavailable runtime module: " + std::string(id));
    if (!module->runtime.register_types)
        throw std::invalid_argument("Runtime module has no registration entry point: " + std::string(id));
    if (!visiting.insert(id).second)
        throw std::invalid_argument("Cyclic runtime module dependency: " + std::string(id));

    for (const auto dependency : module->dependencies)
        select_module(dependency, catalog, selected, visiting);

    visiting.erase(id);
    selected.push_back(*module);
}

} // namespace

std::vector<EditorModule> resolve_project_modules(const omega::ProjectRuntimeConfig& config,
                                                  std::span<const EditorModule> catalog)
{
    std::vector<EditorModule> selected;
    std::unordered_set<std::string_view> visiting;
    for (const auto& id : config.modules)
        select_module(id, catalog, selected, visiting);

    if (config.default_pipeline &&
        std::ranges::none_of(
            selected, [&](const EditorModule& module)
            { return std::ranges::find(module.pipelines, *config.default_pipeline) != module.pipelines.end(); }))
    {
        throw std::invalid_argument("Default pipeline is not provided by the selected runtime modules: " +
                                    *config.default_pipeline);
    }

    return selected;
}

} // namespace omega_editor
