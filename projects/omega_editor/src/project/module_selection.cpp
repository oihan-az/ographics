#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/project/module_selection.hpp>
#include <omega_editor/project/project_modules.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <stdexcept>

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

struct PipelineOption
{
    std::string_view id;
    std::string_view provider;
};

void draw_pipeline_label(const PipelineOption& option, const ImVec2& min, const ImVec2& max, bool selected)
{
    const auto& style = ImGui::GetStyle();
    const float line = ImGui::GetTextLineHeight();
    const float middle = (min.y + max.y) * 0.5f;
    const float icon_x = min.x + style.FramePadding.x;
    const float text_x = icon_x + line + style.ItemInnerSpacing.x;
    const float check_x = max.x - style.FramePadding.x - line;
    const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 accent = ImGui::GetColorU32(ImGuiCol_CheckMark);
    const auto title = option.id.empty() ? std::string_view("None") : option.id;
    auto* draw = ImGui::GetWindowDrawList();

    draw->PushClipRect(min, max, true);
    icons::draw_pipeline(draw, ImVec2(icon_x, middle - line * 0.5f), line, option.id.empty() ? muted : accent);
    if (selected)
        ImGui::RenderCheckMark(draw, ImVec2(check_x, middle - line * 0.35f), accent, line * 0.7f);

    draw->PushClipRect(ImVec2(text_x, min.y), ImVec2(selected ? check_x : max.x, max.y), true);
    const float title_y = middle - (option.provider.empty() ? line * 0.5f : line);
    draw->AddText(fonts::medium(), ImGui::GetFontSize(), ImVec2(text_x, title_y), text, title.data(),
                  title.data() + title.size());
    if (!option.provider.empty())
        draw->AddText(ImVec2(text_x, middle), muted, option.provider.data(),
                      option.provider.data() + option.provider.size());
    draw->PopClipRect();
    draw->PopClipRect();
}

void draw_pipeline_selection(omega::ProjectRuntimeConfig& config, std::span<const EditorModule> catalog)
{
    std::vector<PipelineOption> options(1);
    for (const auto& module : catalog)
    {
        if (std::ranges::find(config.modules, module.runtime.id) == config.modules.end())
            continue;

        const auto provider = module.display_name.empty() ? module.runtime.id : module.display_name;
        for (const auto pipeline : module.pipelines)
            options.push_back({pipeline, provider});
    }
    if (options.size() == 1)
        return;

    ImGui::Spacing();
    ImGui::SeparatorText("Default game pipeline");

    const float line = ImGui::GetTextLineHeight();
    const ImVec2 padding = ImGui::GetStyle().FramePadding;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(padding.x, padding.y + line * 0.5f));
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##DefaultGamePipeline", nullptr, ImGuiComboFlags_CustomPreview))
    {
        for (const auto& option : options)
        {
            const bool selected = option.id.empty() ? !config.default_pipeline : config.default_pipeline == option.id;
            const std::string id(option.id);
            ImGui::PushID(id.c_str());
            if (ImGui::Selectable("##Pipeline", selected, ImGuiSelectableFlags_None,
                                  ImVec2(0, line * 2.0f + padding.y * 2.0f)))
            {
                if (option.id.empty())
                    config.default_pipeline.reset();
                else
                    config.default_pipeline = id;
            }
            if (selected)
                ImGui::SetItemDefaultFocus();
            if (ImGui::IsItemVisible())
                draw_pipeline_label(option, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), selected);
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    if (ImGui::BeginComboPreview())
    {
        const auto id = config.default_pipeline ? std::string_view(*config.default_pipeline) : std::string_view{};
        const auto current = std::ranges::find(options, id, &PipelineOption::id);
        const auto& preview = ImGui::GetCurrentContext()->ComboPreviewData.PreviewRect;
        const PipelineOption unavailable{id, {}};
        draw_pipeline_label(current == options.end() ? unavailable : *current, preview.Min, preview.Max, false);
        ImGui::EndComboPreview();
    }
    ImGui::PopStyleVar();
}

} // namespace

void draw_module_selection(omega::ProjectRuntimeConfig& config, std::span<const EditorModule> catalog,
                           const ModuleLocks& locks)
{
    // Make dependencies visible and keep them selected after disabling a dependent module
    try
    {
        const auto selected = resolve_project_modules({config.modules, {}}, catalog);
        for (const auto& module : selected)
        {
            if (std::ranges::find(config.modules, module.runtime.id) == config.modules.end())
                config.modules.emplace_back(module.runtime.id);
        }
    }
    catch (const std::invalid_argument&)
    {
        // Keep the draft editable if an installed module or dependency is missing
    }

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

        const bool required = std::ranges::any_of(
            catalog,
            [&](const EditorModule& dependent)
            {
                return std::ranges::find(config.modules, dependent.runtime.id) != config.modules.end() &&
                       std::ranges::find(dependent.dependencies, module.runtime.id) != dependent.dependencies.end();
            });

        const char* lock_reason = nullptr;
        if (active && required)
            lock_reason = "Required by another enabled module";
        else if (active && locked != locks.end())
            lock_reason = locked->second.c_str();
        else if (active && provides_default)
            lock_reason = "Choose a different default game pipeline before disabling this module";

        std::vector<EditorModule> to_enable;
        std::string unavailable;
        if (!active && !module.dependencies.empty())
        {
            try
            {
                to_enable = resolve_project_modules({{std::string(module.runtime.id)}, {}}, catalog);
            }
            catch (const std::invalid_argument& error)
            {
                unavailable = error.what();
                lock_reason = unavailable.c_str();
            }
        }

        if (draw_module_row(module, active, lock_reason))
        {
            if (active)
                config.modules.erase(enabled);
            else if (to_enable.empty())
                config.modules.emplace_back(module.runtime.id);
            else
            {
                for (const auto& dependency : to_enable)
                {
                    if (std::ranges::find(config.modules, dependency.runtime.id) == config.modules.end())
                        config.modules.emplace_back(dependency.runtime.id);
                }
            }
        }
    }

    draw_pipeline_selection(config, catalog);
}

} // namespace omega_editor
