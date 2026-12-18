#ifndef OMEGA_EDITOR_SHADOW_MAP_GEN_EDITOR_HPP
#define OMEGA_EDITOR_SHADOW_MAP_GEN_EDITOR_HPP

namespace omega
{

class ShadowMapGen;
class ComponentSystem;

} // namespace omega

namespace omega_editor
{

void edit_shadow_map_gen(omega::ShadowMapGen& shadows, omega::ComponentSystem& components);

} // namespace omega_editor

#endif // OMEGA_EDITOR_SHADOW_MAP_GEN_EDITOR_HPP
