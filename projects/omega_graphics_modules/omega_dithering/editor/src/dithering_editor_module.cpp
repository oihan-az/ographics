#include <omega_dithering_editor/icons.hpp>
#include <omega_dithering_editor/editor_module.hpp>
#include <omega_dithering/runtime.hpp>

#include <omega_dithering/features/post_processing/dithering_feature.hpp>
#include <omega_dithering_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <imgui.h>

namespace omega_editor
{
namespace
{
void register_dithering_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    context.features.register_configurable_feature<omega::DitheringFeature>(
        "Dithering",
        [](omega::DitheringFeature&)
        {
            ImGui::TextDisabled("Interleaved gradient noise");
            ImGui::SetItemTooltip("The header switch controls noise. The pass always converts to RGBA8.");
            return false;
        },
        [](const omega::DitheringFeature& feature) { return feature.settings(); },
        [](omega::DitheringFeature& feature, omega::DitheringSettings settings)
        {
            feature.set_settings(settings);
            return true;
        },
        icons::draw_dithering);
}
} // namespace

EditorModule dithering_editor_module()
{
    return {.runtime = {"omega.dithering", omega::register_dithering_runtime},
            .register_tools = register_dithering_tools,
            .register_debug_visualizations = register_dithering_visualizations,
            .display_name = "Dithering"};
}

} // namespace omega_editor
