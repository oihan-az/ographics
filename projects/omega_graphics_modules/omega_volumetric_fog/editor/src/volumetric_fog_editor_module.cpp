#include <omega_volumetric_fog_editor/editor_module.hpp>
#include <omega_volumetric_fog/runtime.hpp>
#include <omega_volumetric_fog_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega_volumetric_fog_editor/rendering/register_debug_visualizations.hpp>

namespace omega_editor
{

namespace
{

void register_volumetric_fog_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    register_volumetric_fog_feature_editor(context.features);
}

} // namespace

EditorModule volumetric_fog_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.lights", "omega.shadows"};
    return {.runtime = {"omega.volumetric_fog", omega::register_volumetric_fog_runtime},
            .register_tools = register_volumetric_fog_tools,
            .register_debug_visualizations = register_fog_visualizations,
            .display_name = "Volumetric Fog",
            .dependencies = dependencies};
}

} // namespace omega_editor
