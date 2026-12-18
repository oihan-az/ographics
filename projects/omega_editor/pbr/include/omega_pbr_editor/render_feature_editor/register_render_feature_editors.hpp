#ifndef OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
#define OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

class RenderFeatureEditorRegistry;

void register_render_feature_editors(RenderFeatureEditorRegistry& registry, omega::ComponentSystem& components);

} // namespace omega_editor

#endif // OMEGA_EDITOR_REGISTER_RENDER_FEATURE_EDITORS_HPP
