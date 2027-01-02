#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_scene_data_feature.hpp>

#include <orenderer/render_pipeline.hpp>

#include <omega_graphics/graphics_system.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <omega_atmosphere/features/environment/environment_map_gen.hpp>
#include <omega_atmosphere/features/environment/atmosphere_sky_feature.hpp>
#include <omega_dithering/features/post_processing/dithering_feature.hpp>
#include <omega_atmosphere/atmosphere/atmosphere_builder.hpp>
#include <omega_ibl/ibl/ibl.hpp>
#include <omega_ibl/features/environment/irradiance_map_gen.hpp>
#include <omega_tone_mapping/features/post_processing/auto_exposure_feature.hpp>
#include <omega_tone_mapping/features/post_processing/tone_mapping_feature.hpp>
#include <omega_shadows/features/shadows/shadow_map_gen.hpp>
#include <omega_lights/features/lighting/light_data_feature.hpp>
#include <omega_shadows/features/shadows/shadow_data_feature.hpp>
#include <omega_shadows/resources/shadow_debug_resources.hpp>
#include <omega_volumetric_fog/features/volumetric/volumetric_fog_feature.hpp>

#include <omega_graphics/render_view_utils.hpp>

#include <stdexcept>

namespace omega
{

void PbrPipeline::configure(const nlohmann::json& settings)
{
    if (m_pbr_opaque_feature)
        throw std::logic_error("Configure PBR before building its render pipeline");

    m_configuration = decode_pbr_pipeline_configuration(settings);
}

nlohmann::json PbrPipeline::configuration() const
{
    auto settings = m_configuration;
    if (m_pbr_opaque_feature)
        settings.surface = m_pbr_opaque_feature->settings();
    if (m_ibl)
        settings.ibl = m_ibl->settings();
    if (m_environment_map_gen)
        settings.atmosphere = m_environment_map_gen->settings();
    if (m_shadow_map_gen)
    {
        settings.shadow_lod = m_shadow_map_gen->lod_settings();
        settings.shadow_atlas = m_shadow_map_gen->requested_atlas_settings();
        settings.shadow_page_budget = m_shadow_map_gen->requested_page_budget();
    }
    if (m_volumetric_fog_feature)
        settings.fog = m_volumetric_fog_feature->settings();
    if (m_auto_exposure_feature)
        settings.auto_exposure = m_auto_exposure_feature->settings();
    if (m_tone_mapping_feature)
        settings.tone_mapping = m_tone_mapping_feature->settings();
    if (m_dithering_feature)
        settings.dithering = m_dithering_feature->settings();
    return encode_pbr_pipeline_configuration(settings);
}

void PbrPipeline::build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc)
{
    if (m_pbr_opaque_feature)
        throw std::logic_error("PbrPipeline has already been built");

    m_components = &desc.components;
    m_transforms = &desc.transforms;
    m_graphics = &desc.graphics;

    m_camera = desc.camera;
    m_camera_type = desc.camera_type;

    // Resolve both plugins before modifying the graph. Only this pipeline chooses the source
    const auto& modules = desc.graphics.scene_pipelines();
    const auto build_atmosphere = modules.builder<AtmosphereBuilder>();
    const auto build_ibl = modules.builder<IblBuilder>();
    m_environment_map_gen = &build_atmosphere(pipeline, desc, m_configuration.atmosphere);
    const ScenePipelineImage environment{m_environment_map_gen->environment_map(),
                                         m_environment_map_gen->environment_map_view()};
    const IblOutput ibl = build_ibl(pipeline, desc.graphics, environment, m_configuration.ibl);
    m_ibl = ibl.controls;

    m_scene_data = &pipeline.add_feature<PbrSceneDataFeature>(desc.graphics.max_frames_in_flight(), "PBR Scene Data");

    m_scene.textures = GpuSceneTextureTable{PbrGpuScene::MaterialImages, m_scene_data->texture_budget().capacity};

    ShadowMapGenDesc shadow_map_gen_desc{desc.camera,     desc.camera_type, desc.components, desc.events,
                                         desc.transforms, desc.cameras,     desc.graphics};

    shadow_map_gen_desc.atlas_settings = m_configuration.shadow_atlas;
    // The PBR opaque pass binds five material textures and three IBL textures
    shadow_map_gen_desc.reserved_sampled_images = 8;
    shadow_map_gen_desc.lod_settings = m_configuration.shadow_lod;
    m_shadow_map_gen = &pipeline.add_feature<ShadowMapGen>(shadow_map_gen_desc, "Shadow Map Gen.");

    if (m_configuration.shadow_page_budget)
        m_shadow_map_gen->set_page_budget(*m_configuration.shadow_page_budget);

    ShadowDataFeatureDesc shadow_data_desc{*m_shadow_map_gen, desc.components, desc.events, desc.graphics};

    auto* shadow_data_feature = &pipeline.add_feature<ShadowDataFeature>(shadow_data_desc, "Shadow Data Sync");

    pipeline.render_graph().add_explicit_dependency(m_shadow_map_gen->node(), shadow_data_feature->node());

    LightDataFeatureDesc light_data_desc{desc.components, desc.events, desc.transforms, desc.graphics};

    auto* light_data_feature = &pipeline.add_feature<LightDataFeature>(light_data_desc, "Light Data Sync");

    publish_debug_resources(ShadowDebugResources{shadow_data_feature, light_data_feature, shadow_data_feature->node(),
                                                 light_data_feature->node()});

    PbrOpaqueRenderFeatureDesc pbr_opaque_desc{
        ibl.irradiance.image,
        ibl.irradiance.view,
        ibl.prefiltered.image,
        ibl.prefiltered.view,
        ibl.brdf_lut.image,
        ibl.brdf_lut.view,

        *light_data_feature,
        *shadow_data_feature,

        desc.graphics,

        [&graphics = desc.graphics]() { return graphics.current_frame(); },

        [&graphics = desc.graphics]()
        { return RenderExtent{graphics.swapchain().width(), graphics.swapchain().height()}; },

        [this, &cameras = desc.cameras]() { return make_render_view(m_camera, m_camera_type, cameras); },

        [this, &transforms = desc.transforms]()
        {
            return make_render_view_pose(m_camera, transforms);
        }};

    pbr_opaque_desc.settings = m_configuration.surface;
    m_pbr_opaque_feature = &pipeline.add_feature<PbrOpaqueRenderFeature>(pbr_opaque_desc, "PBR Opaque");

    m_scene_data->declare_reads(*m_pbr_opaque_feature->geometry_node(), *m_pbr_opaque_feature->node(),
                                *m_shadow_map_gen->node());

    pipeline.render_graph().add_explicit_dependency(shadow_data_feature->node(), m_pbr_opaque_feature->node());
    pipeline.render_graph().add_explicit_dependency(light_data_feature->node(), m_pbr_opaque_feature->node());

    const AtmosphereSkyFeatureDesc sky_desc{
        *m_environment_map_gen,
        {m_pbr_opaque_feature->out_image(), m_pbr_opaque_feature->out_image_view()},
        {m_pbr_opaque_feature->depth_image(), m_pbr_opaque_feature->depth_image_view()},
        desc.cameras,
        desc.transforms,
        desc.camera_type};
    m_atmosphere_sky = &pipeline.add_feature<AtmosphereSkyFeature>(sky_desc, "Atmosphere Sky");

    // Volumetric fog
    VolumetricFogFeatureDesc volumetric_fog_desc{desc.camera,
                                                 desc.camera_type,

                                                 m_pbr_opaque_feature->out_image(),
                                                 m_pbr_opaque_feature->out_image_view(),

                                                 m_pbr_opaque_feature->depth_image(),
                                                 m_pbr_opaque_feature->depth_image_view(),

                                                 *light_data_feature,
                                                 *shadow_data_feature,

                                                 desc.cameras,
                                                 desc.transforms,
                                                 desc.graphics};

    volumetric_fog_desc.settings = m_configuration.fog;
    m_volumetric_fog_feature = &pipeline.add_feature<VolumetricFogFeature>(volumetric_fog_desc, "Volumetric Fog");

    pipeline.render_graph().add_explicit_dependency(light_data_feature->node(),
                                                    m_volumetric_fog_feature->injection_node());
    pipeline.render_graph().add_explicit_dependency(shadow_data_feature->node(),
                                                    m_volumetric_fog_feature->injection_node());

    AutoExposureFeatureDesc auto_exposure_desc{m_volumetric_fog_feature->out_image(),
                                               m_volumetric_fog_feature->out_image_view()};

    auto_exposure_desc.set_settings(m_configuration.auto_exposure);
    m_auto_exposure_feature = &pipeline.add_feature<AutoExposureFeature>(auto_exposure_desc, "Auto Exposure");

    ToneMappingFeatureDesc tone_mapping_desc{m_volumetric_fog_feature->out_image(),
                                             m_volumetric_fog_feature->out_image_view(),
                                             m_auto_exposure_feature->exposure_buffer(), desc.graphics};

    tone_mapping_desc.exposure = std::exp2(m_configuration.tone_mapping.compensation_ev);
    auto* tone_mapping_feature = &pipeline.add_feature<ToneMappingFeature>(tone_mapping_desc, "Tone Mapping");

    m_tone_mapping_feature = tone_mapping_feature;
    DitheringFeatureDesc dithering_desc{tone_mapping_feature->out_image(), tone_mapping_feature->out_image_view(),
                                        desc.graphics, true};

    dithering_desc.settings = m_configuration.dithering;
    m_dithering_feature = &pipeline.add_feature<DitheringFeature>(dithering_desc, "Dithering");
}

void PbrPipeline::update(const SceneFrameContext& frame)
{
    if (m_camera != frame.camera || m_camera_type != frame.camera_type)
    {
        m_camera = frame.camera;
        m_camera_type = frame.camera_type;

        m_environment_map_gen->set_camera(m_camera);
        m_shadow_map_gen->set_camera(m_camera, m_camera_type);
        m_atmosphere_sky->set_camera_type(m_camera_type);
        m_volumetric_fog_feature->set_camera(m_camera, m_camera_type);
    }

    m_auto_exposure_feature->set_delta_time(frame.delta_time);
}

ScenePipelineOutput PbrPipeline::output() const
{
    return {{m_dithering_feature->out_image(), m_dithering_feature->out_image_view()},
            ScenePipelineImage{m_pbr_opaque_feature->depth_image(), m_pbr_opaque_feature->depth_image_view()}};
}

} // namespace omega
