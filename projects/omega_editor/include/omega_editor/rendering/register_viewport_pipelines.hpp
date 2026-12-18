#ifndef OMEGA_EDITOR_REGISTER_VIEWPORT_PIPELINES_HPP
#define OMEGA_EDITOR_REGISTER_VIEWPORT_PIPELINES_HPP

namespace omega
{
class ScenePipelineRegistry;
} // namespace omega

namespace omega_editor
{

void register_viewport_pipelines(omega::ScenePipelineRegistry& pipelines, bool wireframe_supported);

} // namespace omega_editor

#endif // OMEGA_EDITOR_REGISTER_VIEWPORT_PIPELINES_HPP
