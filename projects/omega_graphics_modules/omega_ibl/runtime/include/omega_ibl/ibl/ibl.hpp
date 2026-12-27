#ifndef OMEGA_IBL_HPP
#define OMEGA_IBL_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>

#include <omega_ibl/ibl/ibl_settings.hpp>

#include <string_view>

namespace omega
{

class AssetSerializationRegistry;
class ComponentSerializationRegistry;

class IrradianceMapGen;

struct IblOutput
{
    ScenePipelineImage irradiance;
    ScenePipelineImage prefiltered;
    ScenePipelineImage brdf_lut;
    IrradianceMapGen* controls;
};

// Input is a linear HDR cubemap with a sampled cube view and a complete mip chain
// All handles belong to the supplied pipeline's render graph
struct IblBuilder
{
    static constexpr std::string_view id = "omega.ibl";
    using Factory = IblOutput (*)(orenderer::RenderPipeline&, GraphicsSystem&, ScenePipelineImage source,
                                  const IblSettings& settings);
};

void register_ibl_runtime(ComponentSerializationRegistry&, AssetSerializationRegistry&, GraphicsSystem&);

} // namespace omega

#endif // OMEGA_IBL_HPP
