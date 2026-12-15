#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_editor/component_highlight/highlights/pbr_opaque_renderable_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

namespace omega_editor
{

void highlight_pbr_opaque_renderable(const omega::PbrOpaqueRenderable& renderable, ComponentHighlightContext& context)
{
    context.draw.mesh_outline(renderable.mesh, context.world_matrix, context.color);
}

} // namespace omega_editor