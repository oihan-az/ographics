#ifndef OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
#define OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class RenderFeatureEditorRegistry;

void register_shadow_feature_editor(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components);
void register_volumetric_fog_feature_editor(RenderFeatureEditorRegistry& registry);

} // namespace omega_editor

#endif // OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
