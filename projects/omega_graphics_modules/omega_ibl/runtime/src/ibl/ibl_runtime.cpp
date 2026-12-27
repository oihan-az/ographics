#include <omega_ibl/ibl/ibl.hpp>
#include <omega_ibl/features/environment/irradiance_map_gen.hpp>
#include <omega_ibl/features/environment/environment_prefilter_feature.hpp>
#include <omega_ibl/features/environment/brdf_lut_gen.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <orenderer/render_pipeline.hpp>

#include <stdexcept>

namespace omega
{
namespace
{

IblOutput build_ibl(orenderer::RenderPipeline& pipeline, GraphicsSystem& graphics, ScenePipelineImage source,
                    const IblSettings& settings)
{
    if (!source.image.is_valid() || !source.view.is_valid())
        throw std::invalid_argument("IBL requires a cubemap image and cube view");

    const IrradianceMapGenDesc diffuse{source.image, source.view, validated_ibl(settings)};
    auto& irradiance = pipeline.add_feature<IrradianceMapGen>(diffuse, "Irradiance Map Gen.");

    EnvironmentPrefilterFeatureDesc specular{source.image, source.view, graphics};
    specular.ibl = &irradiance.settings();
    auto& prefilter = pipeline.add_feature<EnvironmentPrefilterFeature>(specular, "Env. Prefilter");

    auto& lut = pipeline.add_feature<BrdfLutGen>(BrdfLutGenDesc{}, "BRDF LUT Gen.");
    return {{irradiance.irradiance_map(), irradiance.irradiance_map_view()},
            {prefilter.out_image(), prefilter.out_image_view()},
            {lut.brdf_lut(), lut.brdf_lut_view()},
            &irradiance};
}

} // namespace

void register_ibl_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem& graphics)
{
    graphics.scene_pipelines().register_builder<IblBuilder>(build_ibl);
}

} // namespace omega
