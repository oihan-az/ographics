#include <omega_pbr_editor/pbr_editor_module.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>

namespace omega_editor
{

void register_atmosphere_component_editors(ComponentEditorRegistry& registry);

namespace
{

void register_atmosphere_tools(omega::Engine&, const EditorRegistrationContext& context)
{
    register_atmosphere_component_editors(context.components);
}

} // namespace

EditorModule atmosphere_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.lights"};
    return {.runtime = {"omega.atmosphere", omega::register_atmosphere_runtime},
            .register_tools = register_atmosphere_tools,
            .display_name = "Atmosphere",
            .dependencies = dependencies};
}

} // namespace omega_editor
