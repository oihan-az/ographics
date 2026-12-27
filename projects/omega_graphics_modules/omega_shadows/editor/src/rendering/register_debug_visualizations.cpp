#include <omega_shadows_editor/rendering/register_debug_visualizations.hpp>
#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <omega_shadows_editor/rendering/shadow_cascade_visualization.hpp>

#include <omega_shadows/resources/shadow_debug_resources.hpp>
#include <orenderer/render_pipeline.hpp>

namespace omega_editor
{

void register_debug_visualizations(orenderer::RenderPipeline& pipeline, DebugVisualizationRegistry& registry,
                                   const omega::RenderDebugResources& resources,
                                   const omega::ScenePipelineOutput& output, const omega::ScenePipelineDesc& scene,
                                   const std::function<omega::RenderView()>& view,
                                   const std::function<omega::RenderViewPose()>& pose)
{
    const auto* shadows = resources.find<omega::ShadowDebugResources>();
    if (output.depth && shadows && shadows->shadows && shadows->lights && shadows->shadow_node && shadows->light_node)
    {
        ShadowCascadeVisualizationDesc desc{output.color,     *output.depth, *shadows, scene.graphics,
                                            scene.components, view,          pose};
        auto& feature = pipeline.add_feature<ShadowCascadeVisualization>(desc, "Shadow Cascade Visualization");
        registry.register_visualization({"shadow_cascades", "Cascade Selection", "Shadows",
                                         [&feature](bool enabled) { feature.set_enabled(enabled); },
                                         [&feature]()
                                         {
                                             feature.draw_settings();
                                         }});
    }
}

} // namespace omega_editor
