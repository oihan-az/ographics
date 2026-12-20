#include <omega_pbr/pipelines/pbr_pipeline/pbr_pipeline.hpp>

#include <orenderer/render_pipeline.hpp>

#include <omega_graphics/graphics_system.hpp>
#include <omega_pbr/features/geometry/pbr_opaque_feature.hpp>
#include <omega_pbr/features/environment/environment_map_gen.hpp>
#include <omega_pbr/features/environment/atmosphere_selection.hpp>
#include <omega_pbr/features/environment/skybox_feature.hpp>
#include <omega_pbr/features/post_processing/dithering_feature.hpp>
#include <omega_pbr/features/environment/irradiance_map_gen.hpp>
#include <omega_pbr/features/environment/environment_prefilter_feature.hpp>
#include <omega_pbr/features/environment/brdf_lut_gen.hpp>
#include <omega_pbr/features/post_processing/auto_exposure_feature.hpp>
#include <omega_pbr/features/post_processing/tone_mapping_feature.hpp>
#include <omega_pbr/features/shadows/shadow_map_gen.hpp>
#include <omega_pbr/features/lighting/light_data_feature.hpp>
#include <omega_pbr/features/shadows/shadow_data_feature.hpp>
#include <omega_pbr/resources/shadow_debug_resources.hpp>
#include <omega_pbr/features/volumetric/volumetric_fog_feature.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_pbr/renderable/pbr_opaque_renderable.hpp>
#include <omega_pbr/material/materials/opaque_material_gpu_traits.hpp>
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
    if (m_shadow_map_gen)
    {
        settings.shadow_lod = m_shadow_map_gen->lod_settings();
        settings.shadow_page_budget = m_shadow_map_gen->page_budget();
    }
    if (m_volumetric_fog_feature)
        settings.fog = m_volumetric_fog_feature->settings();
    return encode_pbr_pipeline_configuration(settings);
}

void PbrPipeline::build(orenderer::RenderPipeline& pipeline, const ScenePipelineDesc& desc)
{
    if (m_pbr_opaque_feature)
        throw std::logic_error("PbrPipeline has already been built");

    m_camera = desc.camera;
    m_camera_type = desc.camera_type;

    m_entities = &desc.entities;
    m_components = &desc.components;
    m_atmosphere = select_atmosphere(*m_entities, *m_components, m_atmosphere);

    EnvironmentMapGenDesc environment_desc{desc.camera, m_atmosphere, desc.components, desc.transforms, desc.graphics};

    m_environment_map_gen = &pipeline.add_feature<EnvironmentMapGen>(environment_desc, "Env. Map Gen.");

    IrradianceMapGenDesc irradiance_map_gen_desc{m_environment_map_gen->environment_map(),
                                                 m_environment_map_gen->environment_map_view()};

    auto* irradiance_map_gen = &pipeline.add_feature<IrradianceMapGen>(irradiance_map_gen_desc, "Irradiance Map Gen.");

    EnvironmentPrefilterFeatureDesc prefilter_desc{m_environment_map_gen->environment_map(),
                                                   m_environment_map_gen->environment_map_view(), desc.graphics};

    auto* environment_prefilter_feature =
        &pipeline.add_feature<EnvironmentPrefilterFeature>(prefilter_desc, "Env. Prefilter");

    BrdfLutGenDesc brdf_lut_desc{};
    auto* brdf_lut_gen = &pipeline.add_feature<BrdfLutGen>(brdf_lut_desc, "BRDF LUT Gen.");

    ShadowMapGenDesc shadow_map_gen_desc{desc.camera,     desc.camera_type, desc.components, desc.events,
                                         desc.transforms, desc.cameras,     desc.graphics};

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
        irradiance_map_gen->irradiance_map(),
        irradiance_map_gen->irradiance_map_view(),
        environment_prefilter_feature->out_image(),
        environment_prefilter_feature->out_image_view(),
        brdf_lut_gen->brdf_lut(),
        brdf_lut_gen->brdf_lut_view(),

        *light_data_feature,
        *shadow_data_feature,

        desc.graphics,

        [&graphics = desc.graphics]() { return graphics.current_frame(); },

        [&graphics = desc.graphics]()
        { return RenderExtent{graphics.swapchain().width(), graphics.swapchain().height()}; },

        [this, &cameras = desc.cameras]() { return make_render_view(m_camera, m_camera_type, cameras); },

        [this, &transforms = desc.transforms]() { return make_render_view_pose(m_camera, transforms); },

        [&components = desc.components,
         &transforms = desc.transforms](std::vector<RenderItem<PbrOpaqueMaterial>>& items)
        {
            for (Entity entity : components.entities_with<PbrOpaqueRenderable>())
            {
                const auto* renderable = components.get<PbrOpaqueRenderable>(entity);
                if (!renderable)
                    continue;

                items.push_back({renderable->mesh, renderable->material, transforms.get_world_matrix(entity)});
            }
        }};

    m_pbr_opaque_feature = &pipeline.add_feature<PbrOpaqueRenderFeature>(pbr_opaque_desc, "PBR Opaque");

    pipeline.render_graph().add_explicit_dependency(shadow_data_feature->node(), m_pbr_opaque_feature->node());
    pipeline.render_graph().add_explicit_dependency(light_data_feature->node(), m_pbr_opaque_feature->node());

    SkyboxRenderFeatureDesc skybox_desc{desc.camera,
                                        desc.camera_type,

                                        m_environment_map_gen->environment_map(),
                                        m_environment_map_gen->environment_map_view(),

                                        m_pbr_opaque_feature->out_image(),
                                        m_pbr_opaque_feature->out_image_view(),

                                        m_pbr_opaque_feature->depth_image(),
                                        m_pbr_opaque_feature->depth_image_view(),

                                        desc.cameras,
                                        desc.graphics};

    m_skybox_feature = &pipeline.add_feature<SkyboxRenderFeature>(skybox_desc, "Skybox");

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

    m_auto_exposure_feature = &pipeline.add_feature<AutoExposureFeature>(auto_exposure_desc, "Auto Exposure");

    ToneMappingFeatureDesc tone_mapping_desc{m_volumetric_fog_feature->out_image(),
                                             m_volumetric_fog_feature->out_image_view(),
                                             m_auto_exposure_feature->exposure_buffer(), desc.graphics};

    auto* tone_mapping_feature = &pipeline.add_feature<ToneMappingFeature>(tone_mapping_desc, "Tone Mapping");

    DitheringFeatureDesc dithering_desc{tone_mapping_feature->out_image(), tone_mapping_feature->out_image_view(),
                                        desc.graphics, true};

    m_dithering_feature = &pipeline.add_feature<DitheringFeature>(dithering_desc, "Dithering");
}

void PbrPipeline::prepare(AssetUsageContext& usage)
{
    m_shadow_map_gen->prepare(usage);
    m_pbr_opaque_feature->prepare(usage);
}

void PbrPipeline::update(const SceneFrameContext& frame)
{
    if (m_camera != frame.camera || m_camera_type != frame.camera_type)
    {
        m_camera = frame.camera;
        m_camera_type = frame.camera_type;

        m_environment_map_gen->set_camera(m_camera);
        m_shadow_map_gen->set_camera(m_camera, m_camera_type);
        m_skybox_feature->set_camera(m_camera, m_camera_type);
        m_volumetric_fog_feature->set_camera(m_camera, m_camera_type);
    }

    m_atmosphere = select_atmosphere(*m_entities, *m_components, m_atmosphere);
    m_environment_map_gen->set_atmosphere(m_atmosphere);

    m_auto_exposure_feature->set_delta_time(frame.delta_time);
}

ScenePipelineOutput PbrPipeline::output() const
{
    return {{m_dithering_feature->out_image(), m_dithering_feature->out_image_view()},
            ScenePipelineImage{m_pbr_opaque_feature->depth_image(), m_pbr_opaque_feature->depth_image_view()}};
}

} // namespace omega
