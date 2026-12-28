#ifndef OMEGA_DITHERING_EDITOR_REGISTER_DEBUG_VISUALIZATIONS_HPP
#define OMEGA_DITHERING_EDITOR_REGISTER_DEBUG_VISUALIZATIONS_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <omega_graphics/render_view.hpp>
#include <omega_graphics/render_view_pose.hpp>

#include <functional>

namespace omega_editor
{

class DebugVisualizationRegistry;

void register_dithering_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                       const omega::RenderDebugResources& resources,
                                       const omega::ScenePipelineOutput& output, const omega::ScenePipelineDesc& scene,
                                       const std::function<omega::RenderView()>& view,
                                       const std::function<omega::RenderViewPose()>& pose);

} // namespace omega_editor

#endif // OMEGA_DITHERING_EDITOR_REGISTER_DEBUG_VISUALIZATIONS_HPP
