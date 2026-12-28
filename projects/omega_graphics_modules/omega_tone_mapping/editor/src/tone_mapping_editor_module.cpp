#include <omega_tone_mapping_editor/icons.hpp>
#include <omega_tone_mapping_editor/editor_module.hpp>
#include <omega_tone_mapping/runtime.hpp>

#include <omega_tone_mapping_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_tone_mapping/features/post_processing/auto_exposure_feature.hpp>
#include <omega_tone_mapping/features/post_processing/tone_mapping_feature.hpp>
#include <imgui.h>

namespace omega_editor
{

namespace
{
bool edit_meter(omega::AutoExposureFeature& feature)
{
    auto s = feature.settings();
    constexpr auto flags = ImGuiSliderFlags_AlwaysClamp;
    constexpr auto log_flags = flags | ImGuiSliderFlags_Logarithmic;
    ImGui::SeparatorText("Exposure limits");
    bool changed = ImGui::SliderFloat("Minimum", &s.min_exposure, 0.001f, s.max_exposure, "%.3fx", log_flags);
    changed |= ImGui::SliderFloat("Maximum", &s.max_exposure, s.min_exposure, 1024.f, "%.3fx", log_flags);
    changed |= ImGui::SliderFloat("Middle gray", &s.middle_gray, 0.001f, 1.f, "%.3f", flags);
    ImGui::SeparatorText("Adaptation");
    changed |= ImGui::SliderFloat("Brighter scene", &s.speed_up, 0.f, 20.f, "%.2f", flags);
    ImGui::SetItemTooltip("How quickly exposure decreases when the scene gets brighter.");
    changed |= ImGui::SliderFloat("Darker scene", &s.speed_down, 0.f, 20.f, "%.2f", flags);
    ImGui::SetItemTooltip("How quickly exposure increases when the scene gets darker.");
    if (ImGui::TreeNode("Advanced metering"))
    {
        float low = s.low_percentile * 100.f;
        float high = s.high_percentile * 100.f;
        if (ImGui::SliderFloat("Low percentile", &low, 0.f, high - 0.1f, "%.1f%%", flags))
        {
            s.low_percentile = low / 100.f;
            changed = true;
        }
        if (ImGui::SliderFloat("High percentile", &high, low + 0.1f, 100.f, "%.1f%%", flags))
        {
            s.high_percentile = high / 100.f;
            changed = true;
        }
        changed |= ImGui::SliderFloat("Highlight weight", &s.highlight_weight, 0.f, 2.f, "%.2f", flags);
        changed |= ImGui::SliderFloat("Min log2 luminance", &s.min_log_luminance, -20.f, s.max_log_luminance - 0.1f,
                                      "%.1f", flags);
        changed |= ImGui::SliderFloat("Max log2 luminance", &s.max_log_luminance, s.min_log_luminance + 0.1f, 20.f,
                                      "%.1f", flags);
        ImGui::TreePop();
    }
    if (changed)
        feature.set_settings(s);
    return changed;
}

bool edit_tone(omega::ToneMappingFeature& feature)
{
    auto s = feature.settings();
    ImGui::TextDisabled("ACES fitted");
    const bool changed =
        ImGui::SliderFloat("Compensation", &s.compensation_ev, -16.f, 16.f, "%+.2f EV", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Applied after metering. +1 EV doubles the light entering ACES.");
    if (changed)
        feature.set_settings(s);
    return changed;
}

void register_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    const auto read = [](const auto& feature)
    {
        return feature.settings();
    };
    const auto apply = [](auto& feature, const auto& settings)
    {
        feature.set_settings(settings);
        return true;
    };
    context.features.register_configurable_feature<omega::AutoExposureFeature>("Auto Exposure", edit_meter, read, apply,
                                                                               icons::draw_auto_exposure);
    context.features.register_configurable_feature<omega::ToneMappingFeature>("Tone Mapping", edit_tone, read, apply,
                                                                              icons::draw_tone_mapping);
}
} // namespace

EditorModule tone_mapping_editor_module()
{
    return {.runtime = {"omega.tone_mapping", omega::register_tone_mapping_runtime},
            .register_tools = register_tools,
            .register_debug_visualizations = register_tone_mapping_visualizations,
            .display_name = "Tone Mapping"};
}

} // namespace omega_editor
