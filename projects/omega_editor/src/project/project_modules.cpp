#include <omega_editor/project/project_modules.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega_editor
{

std::vector<EditorModule> resolve_project_modules(const omega::ProjectRuntimeConfig& config,
                                                  std::span<const EditorModule> catalog)
{
    std::vector<EditorModule> selected;
    selected.reserve(config.modules.size());

    bool found_pipeline = !config.default_pipeline.has_value();
    for (const auto& id : config.modules)
    {
        const auto module = std::find_if(catalog.begin(), catalog.end(),
                                         [&](const EditorModule& entry) { return entry.runtime.id == id; });
        if (module == catalog.end())
            throw std::invalid_argument("Unavailable runtime module: " + id);
        if (!module->runtime.register_types)
            throw std::invalid_argument("Runtime module has no registration entry point: " + id);

        selected.push_back(*module);
        if (config.default_pipeline &&
            std::ranges::find(module->pipelines, *config.default_pipeline) != module->pipelines.end())
            found_pipeline = true;
    }

    if (!found_pipeline)
        throw std::invalid_argument("Default pipeline is not provided by the selected runtime modules: " +
                                    *config.default_pipeline);

    return selected;
}

} // namespace omega_editor
