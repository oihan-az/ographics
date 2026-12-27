#include <omega_pbr/atmosphere/atmosphere_builder.hpp>
#include <omega_pbr/features/environment/environment_map_gen.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <orenderer/render_pipeline.hpp>

namespace omega
{
namespace
{

EnvironmentMapGen& build_atmosphere(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& scene,
                                    const AtmosphereSettings& settings)
{
    const EnvironmentMapGenDesc desc{scene.camera,     settings,       scene.entities, scene.components,
                                     scene.transforms, scene.graphics, scene.scene};
    return pipeline.add_feature<EnvironmentMapGen>(desc, "Atmosphere");
}

} // namespace

void register_atmosphere_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem& graphics)
{
    graphics.scene_pipelines().register_builder<AtmosphereBuilder>(build_atmosphere);
}

} // namespace omega
