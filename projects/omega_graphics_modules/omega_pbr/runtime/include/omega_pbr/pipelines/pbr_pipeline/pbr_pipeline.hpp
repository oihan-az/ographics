#ifndef OMEGA_PBR_PIPELINE_HPP
#define OMEGA_PBR_PIPELINE_HPP

#include <omega_graphics/pipelines/scene_pipeline.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline_configuration.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>

#include <string_view>

namespace omega
{

inline constexpr std::string_view PBR_SCENE_PIPELINE_ID = "pbr";

class IrradianceMapGen;
class EnvironmentMapGen;
class PbrSceneDataFeature;
class ShadowMapGen;
class PbrOpaqueRenderFeature;
class AtmosphereSkyFeature;
class VolumetricFogFeature;
class AutoExposureFeature;
class ToneMappingFeature;
class DitheringFeature;

class PbrPipeline : public IScenePipeline
{
  public:
    void configure(const nlohmann::json& settings) override;
    nlohmann::json configuration() const override;

    void build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc) override;
    void prepare(AssetUsageContext& usage) override;
    void update(const SceneFrameContext& frame) override;
    ScenePipelineOutput output() const override;

  private:
    PbrGpuScene m_scene{0, UINT32_MAX};
    ComponentSystem* m_components = nullptr;
    TransformSystem* m_transforms = nullptr;
    GraphicsSystem* m_graphics = nullptr;

    PbrPipelineConfiguration m_configuration;
    Entity m_camera{};
    CameraType m_camera_type{};

    IrradianceMapGen* m_ibl = nullptr;
    EnvironmentMapGen* m_environment_map_gen = nullptr;
    PbrSceneDataFeature* m_scene_data = nullptr;
    ShadowMapGen* m_shadow_map_gen = nullptr;
    PbrOpaqueRenderFeature* m_pbr_opaque_feature = nullptr;
    AtmosphereSkyFeature* m_atmosphere_sky = nullptr;
    VolumetricFogFeature* m_volumetric_fog_feature = nullptr;
    AutoExposureFeature* m_auto_exposure_feature = nullptr;
    ToneMappingFeature* m_tone_mapping_feature = nullptr;
    DitheringFeature* m_dithering_feature = nullptr;
};

} // namespace omega

#endif // OMEGA_PBR_PIPELINE_HPP
