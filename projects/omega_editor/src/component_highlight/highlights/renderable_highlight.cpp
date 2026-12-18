#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_editor/component_highlight/highlights/renderable_highlight.hpp>
#include <omega_editor/rendering/highlight_draw_list.hpp>

#include <omega_graphics/renderable/renderable.hpp>

namespace omega_editor
{

void highlight_renderable(const omega::Renderable& renderable, ComponentHighlightContext& context)
{
    context.draw.mesh_outline(renderable.mesh, context.world_matrix, context.color);
}

} // namespace omega_editor
