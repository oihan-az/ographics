#ifndef OMEGA_EDITOR_POINT_LIGHT_HIGHLIGHT_HPP
#define OMEGA_EDITOR_POINT_LIGHT_HIGHLIGHT_HPP

namespace omega
{

struct PointLight;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

void highlight_point_light(const omega::PointLight& light, ComponentHighlightContext& context);

} // namespace omega_editor

#endif // OMEGA_EDITOR_POINT_LIGHT_HIGHLIGHT_HPP
