#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

namespace omega_editor
{

void register_lights_component_editors(ComponentEditorRegistry& registry);
void register_pbr_component_highlights(ComponentHighlightRegistry& registry);

namespace
{

void register_lights_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    register_lights_component_editors(context.components);
    register_pbr_component_highlights(context.highlights);
}

} // namespace

EditorModule lights_editor_module()
{
    return {.runtime = {"omega.lights", omega::register_lights_runtime},
            .register_tools = register_lights_tools,
            .display_name = "Lights"};
}

} // namespace omega_editor
