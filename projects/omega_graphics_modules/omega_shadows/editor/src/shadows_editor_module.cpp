#include <omega_shadows_editor/editor_module.hpp>
#include <omega_shadows/runtime.hpp>
#include <omega_shadows_editor/render_feature_editor/register_render_feature_editors.hpp>
#include <omega/engine/engine.hpp>
#include <omega_shadows_editor/rendering/register_debug_visualizations.hpp>

namespace omega_editor
{

void register_shadows_component_editors(ComponentEditorRegistry& registry);

namespace
{

void register_shadows_tools(omega::Engine& engine, const EditorRegistrationContext& context)
{
    register_shadows_component_editors(context.components);
    register_shadow_feature_editor(context.features, engine.components());
}

} // namespace

EditorModule shadows_editor_module()
{
    static constexpr std::string_view dependencies[] = {"omega.lights", "omega.opaque_material"};
    return {.runtime = {"omega.shadows", omega::register_shadows_runtime},
            .register_tools = register_shadows_tools,
            .register_debug_visualizations = register_debug_visualizations,
            .display_name = "Shadows",
            .dependencies = dependencies};
}

} // namespace omega_editor
