#ifndef OMEGA_PBR_PIPELINE_HPP
#define OMEGA_PBR_PIPELINE_HPP

#include <omega/graphics/pipelines/scene_pipeline.hpp>

#include <string_view>

namespace omega
{

inline constexpr std::string_view PBR_SCENE_PIPELINE_ID = "pbr";

class EnvironmentMapGen;
class ShadowMapGen;
class PbrOpaqueRenderFeature;
class SkyboxRenderFeature;
class VolumetricFogFeature;
class AutoExposureFeature;
class DitheringFeature;

class PbrPipeline : public IScenePipeline
{
  public:
    void build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc) override;
    void prepare(AssetUsageContext& usage) override;
    void update(const SceneFrameContext& frame) override;
    ScenePipelineOutput output() const override;

  private:
    Entity m_camera{};
    CameraType m_camera_type{};

    const EntitySystem* m_entities = nullptr;
    const ComponentSystem* m_components = nullptr;
    Entity m_atmosphere{};

    EnvironmentMapGen* m_environment_map_gen = nullptr;
    ShadowMapGen* m_shadow_map_gen = nullptr;
    PbrOpaqueRenderFeature* m_pbr_opaque_feature = nullptr;
    SkyboxRenderFeature* m_skybox_feature = nullptr;
    VolumetricFogFeature* m_volumetric_fog_feature = nullptr;
    AutoExposureFeature* m_auto_exposure_feature = nullptr;
    DitheringFeature* m_dithering_feature = nullptr;
};

} // namespace omega

#endif // OMEGA_PBR_PIPELINE_HPP
