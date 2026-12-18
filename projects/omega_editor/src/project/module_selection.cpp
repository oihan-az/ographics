#include <omega_editor/project/module_selection.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor
{

namespace
{

bool draw_module_row(const EditorModule& module, bool enabled, const char* lock_reason)
{
    const std::string id(module.runtime.id);
    const auto name = module.display_name.empty() ? module.runtime.id : module.display_name;
    const char* state = lock_reason ? "Locked" : enabled ? "Enabled" : "Disabled";
    const auto& style = ImGui::GetStyle();
    const float line = ImGui::GetTextLineHeight();
    const float row_height = line * 2.0f + style.FramePadding.y * 2.0f;
    const float icon_size = line;
    const float padding = style.FramePadding.x + 4.0f;

    ImGui::PushID(id.c_str());
    ImGui::BeginDisabled(lock_reason != nullptr);
    const bool clicked = ImGui::Selectable("##Module", enabled, ImGuiSelectableFlags_None, ImVec2(0, row_height));
    ImGui::EndDisabled();
    if (lock_reason && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", lock_reason);

    if (ImGui::IsItemVisible())
    {
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        auto* draw = ImGui::GetWindowDrawList();
        const float middle = (min.y + max.y) * 0.5f;
        const float state_x = max.x - padding - ImGui::CalcTextSize(state).x;
        const float name_x = min.x + padding + icon_size + style.ItemInnerSpacing.x;
        const float name_limit = std::max(name_x, state_x - icon_size - padding);
        const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
        const ImU32 muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImU32 accent = ImGui::GetColorU32(enabled ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled);

        draw->PushClipRect(min, max, true);
        icons::draw_module(draw, ImVec2(min.x + padding, middle - icon_size * 0.5f), icon_size, accent);
        draw->AddText(ImVec2(state_x, middle - line * 0.5f), enabled ? text : muted, state);
        if (lock_reason)
            icons::draw_lock(draw, ImVec2(state_x - icon_size - style.ItemInnerSpacing.x, middle - icon_size * 0.5f),
                             icon_size, muted);

        draw->PushClipRect(ImVec2(name_x, min.y), ImVec2(name_limit, max.y), true);
        if (name == module.runtime.id)
        {
            draw->AddText(fonts::medium(), ImGui::GetFontSize(), ImVec2(name_x, middle - line * 0.5f), text,
                          name.data(), name.data() + name.size());
        }
        else
        {
            draw->AddText(fonts::medium(), ImGui::GetFontSize(), ImVec2(name_x, middle - line), text, name.data(),
                          name.data() + name.size());
            draw->AddText(ImVec2(name_x, middle), muted, id.c_str());
        }
        draw->PopClipRect();
        draw->PopClipRect();
    }

    ImGui::PopID();
    return clicked;
}

} // namespace

void draw_module_selection(omega::ProjectRuntimeConfig& config, std::span<const EditorModule> catalog,
                           const ModuleLocks& locks)
{
    ImGui::SeparatorText("Modules");
    if (catalog.empty())
        ImGui::TextDisabled("No modules installed");

    for (const auto& module : catalog)
    {
        const auto enabled = std::ranges::find(config.modules, module.runtime.id);
        const bool active = enabled != config.modules.end();
        const auto locked = locks.find(std::string(module.runtime.id));
        const bool provides_default =
            config.default_pipeline &&
            std::ranges::find(module.pipelines, *config.default_pipeline) != module.pipelines.end();

        const char* lock_reason = nullptr;
        if (active && locked != locks.end())
            lock_reason = locked->second.c_str();
        else if (active && provides_default)
            lock_reason = "Choose a different default game pipeline before disabling this module";

        if (draw_module_row(module, active, lock_reason))
        {
            if (active)
                config.modules.erase(enabled);
            else
                config.modules.emplace_back(module.runtime.id);
        }
    }

    const bool has_pipeline =
        std::ranges::any_of(catalog,
                            [&](const EditorModule& module)
                            {
                                return !module.pipelines.empty() &&
                                       std::ranges::find(config.modules, module.runtime.id) != config.modules.end();
                            });
    if (!has_pipeline)
        return;

    ImGui::Spacing();
    ImGui::TextUnformatted("Default game pipeline");
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##DefaultGamePipeline", config.default_pipeline ? config.default_pipeline->c_str() : "None"))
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
