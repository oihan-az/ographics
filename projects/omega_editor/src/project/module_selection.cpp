#include <omega_editor/project/module_selection.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor
{

void draw_module_selection(omega::ProjectRuntimeConfig& config, std::span<const EditorModule> catalog,
                           const ModuleLocks& locks)
{
    for (const auto& module : catalog)
    {
        const std::string id(module.runtime.id);
        const auto enabled = std::find(config.modules.begin(), config.modules.end(), id);
        bool checked = enabled != config.modules.end();
        const auto locked = locks.find(id);
        const bool provides_default =
            config.default_pipeline &&
            std::ranges::find(module.pipelines, *config.default_pipeline) != module.pipelines.end();
        ImGui::BeginDisabled(checked && (locked != locks.end() || provides_default));
        const bool changed = ImGui::Checkbox(id.c_str(), &checked);
        ImGui::EndDisabled();
        if (checked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            if (locked != locks.end())
                ImGui::SetTooltip("%s", locked->second.c_str());
            else if (provides_default)
                ImGui::SetTooltip("Choose a different default game pipeline before disabling this module");
        }

        if (changed)
        {
            if (checked)
                config.modules.push_back(id);
            else
                config.modules.erase(enabled);
        }
    }

    if (ImGui::BeginCombo("Default game pipeline", config.default_pipeline ? config.default_pipeline->c_str() : "None"))
    {
        if (ImGui::Selectable("None", !config.default_pipeline))
            config.default_pipeline.reset();

        for (const auto& module : catalog)
        {
            if (std::ranges::find(config.modules, module.runtime.id) == config.modules.end())
                continue;
            for (const auto pipeline : module.pipelines)
            {
                const std::string id(pipeline);
                if (ImGui::Selectable(id.c_str(), config.default_pipeline == id))
                    config.default_pipeline = id;
            }
        }
        ImGui::EndCombo();
    }
}

} // namespace omega_editor
