#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>

namespace omega
{

void register_pbr_pipeline_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&,
                                   GraphicsSystem& graphics)
{
    graphics.scene_pipelines().register_pipeline<PbrPipeline>(PBR_SCENE_PIPELINE_ID, "PBR");
}

} // namespace omega
