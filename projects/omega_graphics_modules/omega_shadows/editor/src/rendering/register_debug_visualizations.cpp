#include <omega_shadows/features/shadows/shadow_map_gen.hpp>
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
        const omega::ShadowMapGen* generator = nullptr;
        for (const auto& feature : pipeline.features())
            if ((generator = dynamic_cast<const omega::ShadowMapGen*>(feature.get())))
                break;
        ShadowCascadeVisualizationDesc desc{output.color,     *output.depth, *shadows, scene.graphics,
                                            scene.components, view,          pose,     generator};
        auto& feature = pipeline.add_feature<ShadowCascadeVisualization>(desc, "Shadow Cascade Visualization");
        using Mode = ShadowCascadeVisualization::Mode;
        const auto add = [&](Mode mode, const char* id, const char* name)
        {
            registry.register_visualization({id, name, "Shadows",
                                             [&feature, mode](bool enabled) { feature.select(mode, enabled); },
                                             [&feature]()
                                             {
                                                 feature.draw_settings();
                                             }});
        };
        add(Mode::Cascades, "shadow_cascades", "Cascade Selection");
        add(Mode::UV, "shadow_tile_uv", "Shadow UV");
        add(Mode::Depth, "shadow_tile_depth", "Shadow Map Depth");
        add(Mode::Atlas, "shadow_atlas_footprint", "Light Atlas Footprint");
    }
}

} // namespace omega_editor
