#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr_editor/rendering/register_debug_visualizations.hpp>
#include <omega_pbr/ibl/ibl.hpp>

#include <ogfx/sampler.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_pbr/features/environment/irradiance_map_gen.hpp>
#include <imgui.h>

namespace omega_editor
{
namespace
{
bool edit_ibl(omega::IrradianceMapGen& feature)
{
    auto s = feature.settings();
    constexpr auto flags = ImGuiSliderFlags_AlwaysClamp;
    ImGui::SeparatorText("Diffuse irradiance");
    bool changed = ImGui::SliderFloat("Diffuse intensity", &s.diffuse_intensity, 0.f, 8.f, "%.2f", flags);
    changed |= ImGui::SliderInt("Diffuse samples", &s.diffuse_samples, 1, 1024, "%d", flags);
    ImGui::SeparatorText("Specular reflections");
    changed |= ImGui::SliderFloat("Specular intensity", &s.specular_intensity, 0.f, 8.f, "%.2f", flags);
    changed |= ImGui::SliderInt("Specular samples", &s.specular_samples, 1, 1024, "%d", flags);
    ImGui::SetItemTooltip("Higher sample counts increase GPU time for rough reflections.");
    if (ImGui::Button("Reset IBL defaults"))
    {
        s = {};
        changed = true;
    }
    if (changed)
        feature.set_settings(s);
    return changed;
}

void register_ibl_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    context.features.register_configurable_feature<omega::IrradianceMapGen>(
        "Image-Based Lighting", edit_ibl, [](const omega::IrradianceMapGen& f) { return f.settings(); },
        [](omega::IrradianceMapGen& f, const omega::IblSettings& s)
        {
            f.set_settings(s);
            return true;
        },
        icons::draw_atmosphere);
}
} // namespace

EditorModule ibl_editor_module()
{
    return {.runtime = {omega::IblBuilder::id, omega::register_ibl_runtime},
            .register_tools = register_ibl_tools,
            .register_debug_visualizations = register_ibl_visualizations,
            .display_name = "Image-Based Lighting"};
}

} // namespace omega_editor
