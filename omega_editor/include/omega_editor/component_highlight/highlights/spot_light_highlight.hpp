#ifndef OMEGA_EDITOR_SPOT_LIGHT_HIGHLIGHT_HPP
#define OMEGA_EDITOR_SPOT_LIGHT_HIGHLIGHT_HPP

namespace omega
{

struct SpotLight;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_spot_light(const omega::SpotLight& light, ComponentHighlightContext& context);

} // namespace omega_editor

#endif // OMEGA_EDITOR_SPOT_LIGHT_HIGHLIGHT_HPP
