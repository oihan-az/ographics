#include <omega/graphics/graphics_system.hpp>
#include <omega_editor/rendering/ui_pipeline.hpp>
#include <omega_editor/rendering/ui_feature.hpp>
#include <omega_editor/rendering/selection_highlight_feature.hpp>

#include <omega/graphics/pipelines/raster_pipeline/features/pbr_opaque_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/to_swapchain_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/environment_map_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/skybox_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/dithering_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/irradiance_map_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/environment_prefilter_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/brdf_lut_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/auto_exposure_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/tone_mapping_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/shadow_map_gen.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/light_data_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/shadow_data_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/volumetric_fog_feature.hpp>

#include <omega/core/component/component_system.hpp>
#include <omega/transform/transform_system.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/material/materials/opaque_material_gpu_traits.hpp>

#include <omega/graphics/render_view_utils.hpp>

#include <imgui.h>

namespace omega_editor
{

void UIPipeline::setup(UIPipelineDesc& desc)
{
    m_camera = desc.camera;
    m_camera_type = desc.camera_type;

    omega::EnvironmentMapGenDesc environment_desc{desc.camera, desc.atmosphere, desc.components, desc.transforms,
                                                  desc.graphics};

    m_environment_map_gen = &add_feature<omega::EnvironmentMapGen>(environment_desc, "Env. Map Gen.");

    omega::IrradianceMapGenDesc irradiance_map_gen_desc{m_environment_map_gen->environment_map(),
                                                        m_environment_map_gen->environment_map_view()};

    m_irradiance_map_gen = &add_feature<omega::IrradianceMapGen>(irradiance_map_gen_desc, "Irradiance Map Gen.");

    omega::EnvironmentPrefilterFeatureDesc prefilter_desc{m_environment_map_gen->environment_map(),
                                                          m_environment_map_gen->environment_map_view(), desc.graphics};

    m_environment_prefilter_feature =
        &add_feature<omega::EnvironmentPrefilterFeature>(prefilter_desc, "Env. Prefilter");

    omega::BrdfLutGenDesc brdf_lut_desc{};
    m_brdf_lut_gen = &add_feature<omega::BrdfLutGen>(brdf_lut_desc, "BRDF LUT Gen.");

    omega::ShadowMapGenDesc shadow_map_gen_desc{desc.camera,     desc.camera_type, desc.components, desc.events,
                                                desc.transforms, desc.cameras,     desc.graphics};

    m_shadow_map_gen = &add_feature<omega::ShadowMapGen>(shadow_map_gen_desc, "Shadow Map Gen.");

    omega::ShadowDataFeatureDesc shadow_data_desc{*m_shadow_map_gen, desc.components, desc.events, desc.graphics};

    m_shadow_data_feature = &add_feature<omega::ShadowDataFeature>(shadow_data_desc, "Shadow Data Sync");

    m_render_graph.add_explicit_dependency(m_shadow_map_gen->node(), m_shadow_data_feature->node());

    omega::LightDataFeatureDesc light_data_desc{desc.components, desc.events, desc.transforms, desc.graphics};

    m_light_data_feature = &add_feature<omega::LightDataFeature>(light_data_desc, "Light Data Sync");

    omega::PbrOpaqueRenderFeatureDesc pbr_opaque_desc{
        m_irradiance_map_gen->irradiance_map(),
        m_irradiance_map_gen->irradiance_map_view(),
        m_environment_prefilter_feature->out_image(),
        m_environment_prefilter_feature->out_image_view(),
        m_brdf_lut_gen->brdf_lut(),
        m_brdf_lut_gen->brdf_lut_view(),

        *m_light_data_feature,
        *m_shadow_data_feature,

        desc.graphics,

        [&graphics = desc.graphics]() { return graphics.current_frame(); },

        [&graphics = desc.graphics]()
        { return omega::RenderExtent{graphics.swapchain().width(), graphics.swapchain().height()}; },

        [this, &cameras = desc.cameras]() { return omega::make_render_view(m_camera, m_camera_type, cameras); },

        [this, &transforms = desc.transforms]() { return omega::make_render_view_pose(m_camera, transforms); },

        [&components = desc.components,
         &transforms = desc.transforms](std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>>& items)
        {
            for (omega::Entity entity : components.entities_with<omega::PbrOpaqueRenderable>())
            {
                const auto* renderable = components.get<omega::PbrOpaqueRenderable>(entity);
                if (!renderable)
                    continue;

                items.push_back({renderable->mesh, renderable->material, transforms.get_world_matrix(entity)});
            }
        }};

    m_pbr_opaque_feature = &add_feature<omega::PbrOpaqueRenderFeature>(pbr_opaque_desc, "PBR Opaque");

    m_render_graph.add_explicit_dependency(m_shadow_data_feature->node(), m_pbr_opaque_feature->node());
    m_render_graph.add_explicit_dependency(m_light_data_feature->node(), m_pbr_opaque_feature->node());

    omega::SkyboxRenderFeatureDesc skybox_desc{desc.camera,
                                               desc.camera_type,

                                               m_environment_map_gen->environment_map(),
                                               m_environment_map_gen->environment_map_view(),

                                               m_pbr_opaque_feature->out_image(),
                                               m_pbr_opaque_feature->out_image_view(),

                                               m_pbr_opaque_feature->depth_image(),
                                               m_pbr_opaque_feature->depth_image_view(),

                                               desc.cameras,
                                               desc.graphics};

    m_skybox_feature = &add_feature<omega::SkyboxRenderFeature>(skybox_desc, "Skybox");

    // Volumetric fog
    omega::VolumetricFogFeatureDesc volumetric_fog_desc{desc.camera,
                                                        desc.camera_type,

                                                        m_pbr_opaque_feature->out_image(),
                                                        m_pbr_opaque_feature->out_image_view(),

                                                        m_pbr_opaque_feature->depth_image(),
                                                        m_pbr_opaque_feature->depth_image_view(),

                                                        *m_light_data_feature,
                                                        *m_shadow_data_feature,

                                                        desc.cameras,
                                                        desc.transforms,
                                                        desc.graphics};

    m_volumetric_fog_feature = &add_feature<omega::VolumetricFogFeature>(volumetric_fog_desc, "Volumetric Fog");

    m_render_graph.add_explicit_dependency(m_light_data_feature->node(), m_volumetric_fog_feature->injection_node());
    m_render_graph.add_explicit_dependency(m_shadow_data_feature->node(), m_volumetric_fog_feature->injection_node());

    omega::AutoExposureFeatureDesc auto_exposure_desc{m_volumetric_fog_feature->out_image(),
                                                      m_volumetric_fog_feature->out_image_view()};

    m_auto_exposure_feature = &add_feature<omega::AutoExposureFeature>(auto_exposure_desc, "Auto Exposure");

    omega::ToneMappingFeatureDesc tone_mapping_desc{m_volumetric_fog_feature->out_image(),
                                                    m_volumetric_fog_feature->out_image_view(),
                                                    m_auto_exposure_feature->exposure_buffer(), desc.graphics};

    m_tone_mapping_feature = &add_feature<omega::ToneMappingFeature>(tone_mapping_desc, "Tone Mapping");

    omega::DitheringFeatureDesc dithering_desc{m_tone_mapping_feature->out_image(),
                                               m_tone_mapping_feature->out_image_view(), desc.graphics, true};

    m_dithering_feature = &add_feature<omega::DitheringFeature>(dithering_desc, "Dithering");

    SelectionHighlightFeatureDesc highlight_desc{.color_image = m_dithering_feature->out_image(),
                                                 .color_image_view = m_dithering_feature->out_image_view(),
                                                 .depth_image = m_pbr_opaque_feature->depth_image(),
                                                 .depth_image_view = m_pbr_opaque_feature->depth_image_view(),
                                                 .graphics = desc.graphics,
                                                 .draw_list = desc.highlight_draw_list,
                                                 .settings = desc.highlight_settings,
                                                 .view = [this, &cameras = desc.cameras]()
                                                 {
                                                     return omega::make_render_view(m_camera, m_camera_type, cameras);
                                                 }};

    m_selection_highlight_feature = &add_feature<SelectionHighlightFeature>(highlight_desc, "Selection Highlights");

    omega::ToSwapchainDesc to_swapchain_desc{m_dithering_feature->out_image(), desc.graphics};

    m_to_swapchain = &add_feature<omega::ToSwapchain>(to_swapchain_desc, "To Swapchain");

    UIFeatureDesc ui_feature_desc{m_to_swapchain->swapchain_images(), desc.imgui_layer, desc.platform, desc.graphics};

    add_feature<UIFeature>(ui_feature_desc, "UI");
}

void UIPipeline::prepare(omega::AssetUsageContext& usage)
{
    m_shadow_map_gen->prepare(usage);
    m_pbr_opaque_feature->prepare(usage);
    m_selection_highlight_feature->prepare(usage);
}

void UIPipeline::set_viewport(const omega::RenderRegion& region)
{
    m_to_swapchain->set_destination_region(region);
    const ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg);
    m_to_swapchain->set_clear_color({color.x, color.y, color.z, color.w});
    m_selection_highlight_feature->set_viewport_size(region.width, region.height);
}

void UIPipeline::set_camera(omega::Entity camera, omega::CameraType camera_type)
{
    m_camera = camera;
    m_camera_type = camera_type;

    m_environment_map_gen->set_camera(camera);
    m_shadow_map_gen->set_camera(camera, camera_type);
    m_skybox_feature->set_camera(camera, camera_type);
    m_volumetric_fog_feature->set_camera(camera, camera_type);
}

} // namespace omega_editor
