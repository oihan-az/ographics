#ifndef OMEGA_EDITOR_RENDERABLE_HIGHLIGHT_HPP
#define OMEGA_EDITOR_RENDERABLE_HIGHLIGHT_HPP

namespace omega
{

struct Renderable;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_renderable(const omega::Renderable& renderable, ComponentHighlightContext& context);

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDERABLE_HIGHLIGHT_HPP
