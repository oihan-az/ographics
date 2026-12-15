#ifndef OMEGA_EDITOR_PBR_OPAQUE_RENDERABLE_HIGHLIGHT_HPP
#define OMEGA_EDITOR_PBR_OPAQUE_RENDERABLE_HIGHLIGHT_HPP

#include <omega/renderable/pbr_opaque_renderable.hpp>

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_pbr_opaque_renderable(const omega::PbrOpaqueRenderable& renderable, ComponentHighlightContext& context);

} // namespace omega_editor

#endif