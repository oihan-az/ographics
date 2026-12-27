#ifndef OMEGA_SHADOWS_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
#define OMEGA_SHADOWS_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class RenderFeatureEditorRegistry;

void register_shadow_feature_editor(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components);

} // namespace omega_editor

#endif // OMEGA_SHADOWS_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
