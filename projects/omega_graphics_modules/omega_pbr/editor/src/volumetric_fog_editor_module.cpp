#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_pbr_editor/render_feature_editor/register_render_feature_editors.hpp>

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
            .display_name = "Volumetric Fog",
            .dependencies = dependencies};
}

} // namespace omega_editor
