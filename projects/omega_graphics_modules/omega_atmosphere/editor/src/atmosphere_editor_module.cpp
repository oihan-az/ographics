#include <omega_atmosphere_editor/editor_module.hpp>
#include <omega_atmosphere/atmosphere/atmosphere_builder.hpp>
#include <omega_atmosphere_editor/rendering/register_debug_visualizations.hpp>
#include <omega_atmosphere/runtime.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_atmosphere_editor/render_feature_editor/editors/atmosphere_editor.hpp>
#include <omega_atmosphere/features/environment/environment_map_gen.hpp>

namespace omega_editor
{

namespace
{

void register_atmosphere_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    context.features.register_configurable_feature<omega::EnvironmentMapGen>(
        "Atmosphere", edit_atmosphere, [](const omega::EnvironmentMapGen& feature) { return feature.settings(); },
        [](omega::EnvironmentMapGen& feature, const omega::AtmosphereSettings& settings)
        {
            feature.set_settings(settings);
            return true;
        },
        icons::draw_atmosphere);
}

} // namespace

EditorModule atmosphere_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.lights"};
    return {.runtime = {omega::AtmosphereBuilder::id, omega::register_atmosphere_runtime},
            .register_tools = register_atmosphere_tools,
            .register_debug_visualizations = register_atmosphere_visualizations,
            .display_name = "Atmosphere",
            .dependencies = dependencies};
}

} // namespace omega_editor
