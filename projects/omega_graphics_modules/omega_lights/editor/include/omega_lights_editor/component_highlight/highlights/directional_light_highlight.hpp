#ifndef OMEGA_EDITOR_DIRECTIONAL_LIGHT_HIGHLIGHT_HPP
#define OMEGA_EDITOR_DIRECTIONAL_LIGHT_HIGHLIGHT_HPP

namespace omega
{

struct DirectionalLight;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_directional_light(const omega::DirectionalLight& light, ComponentHighlightContext& context);

} // namespace omega_editor

#endif // OMEGA_EDITOR_DIRECTIONAL_LIGHT_HIGHLIGHT_HPP
