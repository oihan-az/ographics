#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_pbr_surface_editor/component_editor/editors/pbr_opaque_renderable_editor.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>

namespace omega_editor
{

void register_pbr_surface_component_editors(ComponentEditorRegistry& registry)
{
    registry.register_component<omega::PbrOpaqueRenderable>("PBR Opaque Renderable", edit_pbr_opaque_renderable,
                                                            icons::draw_model, 1, true);
}

} // namespace omega_editor
