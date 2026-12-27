#ifndef OMEGA_EDITOR_PBR_OPAQUE_RENDERABLE_EDITOR_HPP
#define OMEGA_EDITOR_PBR_OPAQUE_RENDERABLE_EDITOR_HPP

#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>

namespace omega_editor
{

struct ComponentEditorContext;

bool edit_pbr_opaque_renderable(omega::PbrOpaqueRenderable& renderable, ComponentEditorContext& ctx);

} // namespace omega_editor

#endif // OMEGA_EDITOR_PBR_OPAQUE_RENDERABLE_EDITOR_HPP
