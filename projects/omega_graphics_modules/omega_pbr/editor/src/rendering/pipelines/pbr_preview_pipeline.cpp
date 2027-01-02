#include <omega_pbr_editor/rendering/pipelines/pbr_preview_pipeline.hpp>

#include <omega_pbr_editor/rendering/static_light_data_feature.hpp>
#include <omega_pbr_editor/rendering/empty_shadow_data_feature.hpp>
#include <omega_atmosphere/atmosphere/atmosphere.hpp>
#include <omega_atmosphere/atmosphere/atmosphere_builder.hpp>
#include <omega_ibl/ibl/ibl.hpp>
#include <omega_tone_mapping/features/post_processing/tone_mapping_feature.hpp>
#include <ogfx/buffer.hpp>
#include <omega_lights/resources/gpu_light_data.hpp>
#include <omega/core/math/angle.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>
#include <omega_graphics/mesh/vertex.hpp>

#include <cmath>
#include <utility>

namespace omega_editor
{

namespace
{

// Keep exposure independent of material, camera and the amount of transparent background
constexpr float preview_exposure = 0.8f;
// The same light drives the atmosphere and the surface. Reducing the light to 3/8
// and scaling both IBL gains by 8/3 preserves the sky while dimming direct lighting
constexpr float preview_sun_intensity = 2.25f;
constexpr float preview_diffuse_intensity = 8.0f / 3.0f;
constexpr float preview_specular_intensity = 8.0f;

} // namespace

void PbrPreviewPipeline::setup(PbrPreviewPipelineDesc& desc)
{
    const auto& modules = desc.graphics.scene_pipelines();
    const auto build_sky = modules.builder<omega::StaticAtmosphereBuilder>();
    const auto build_ibl = modules.builder<omega::IblBuilder>();

    m_graphics = &desc.graphics;

    auto& assets = desc.graphics.assets();

    omega::OpaqueMaterial opaque{};
    opaque.base_color_factor = {0.65f, 0.65f, 0.65f, 1.0f};
    const auto opaque_handle = assets.create(opaque, {"Mesh preview opaque", omega::ResidencyPolicy::Pinned});

    omega::PbrOpaqueMaterial material{};
    material.opaque_material = opaque_handle;
    material.metallic_factor = 0.0f;
    material.roughness_factor = 0.65f;
    m_default_material = assets.create(material, {"Mesh preview material", omega::ResidencyPolicy::Pinned});

    StaticLightDataFeatureDesc light_desc{};

    StaticLight<omega::DirectionalLight> directional{};

    directional.light.color = {1.0f, 1.0f, 1.0f};
    directional.light.intensity = preview_sun_intensity;

    // With the camera on +Z, the third column points toward the upper-left sun
    const float yaw = omega::radians(-30.0f);
    const float elevation = omega::radians(45.0f);
    const float cy = std::cos(yaw);
    const float sy = std::sin(yaw);
    const float ce = std::cos(elevation);
    const float se = std::sin(elevation);

    directional.m2w[0] = omega::Vector4(cy, 0.0f, -sy, 0.0f);
    directional.m2w[1] = omega::Vector4(-sy * se, ce, -cy * se, 0.0f);
    directional.m2w[2] = omega::Vector4(sy * ce, se, cy * ce, 0.0f);

    light_desc.directional_lights.push_back(directional);

    auto* light_data_feature = &add_feature<StaticLightDataFeature>(light_desc, "Static Light Data");

    EmptyShadowDataFeatureDesc shadow_desc{light_data_feature->light_counts(0)};

    auto* shadow_data_feature = &add_feature<EmptyShadowDataFeature>(shadow_desc, "Empty Shadow Data");

    // Use the same light packing as StaticLightDataFeature, independent of the current scene
    const auto sun = omega::gpu_component_data(directional.light, directional.m2w);
    omega::AtmosphereSettings atmosphere{};
    atmosphere.cubemap_resolution = 256;
    const auto environment = build_sky(*this, atmosphere, sun);
    omega::IblSettings ibl_settings{};
    ibl_settings.diffuse_intensity = preview_diffuse_intensity;
    ibl_settings.specular_intensity = preview_specular_intensity;
    const auto ibl = build_ibl(*this, desc.graphics, environment, ibl_settings);

    omega::PbrOpaqueRenderFeatureDesc pbr_desc{.irradiance_map = ibl.irradiance.image,
                                               .irradiance_map_view = ibl.irradiance.view,

                                               .environment_map = ibl.prefiltered.image,
                                               .environment_map_view = ibl.prefiltered.view,

                                               .brdf_lut = ibl.brdf_lut.image,
                                               .brdf_lut_view = ibl.brdf_lut.view,

                                               .lights = *light_data_feature,
                                               .shadows = *shadow_data_feature,
                                               .graphics = desc.graphics,

                                               .frame_index = [&graphics = desc.graphics]()
                                               { return graphics.current_frame(); },

                                               .extent = [this]() { return extent(); },

                                               .view = [this]() { return view(); },

                                               .view_pose = [this]() { return view_pose(); },

                                               .clear_color = {0.0f, 0.0f, 0.0f, 0.0f}};

    m_pbr_opaque_feature = &add_feature<omega::PbrOpaqueRenderFeature>(pbr_desc, "PBR Opaque");

    auto& rg = render_graph();

    rg.add_explicit_dependency(light_data_feature->node(), m_pbr_opaque_feature->node());

    rg.add_explicit_dependency(shadow_data_feature->node(), m_pbr_opaque_feature->node());

    // The existing tone mapper multiplies its exposure by one float from the exposure buffer
    // Bind unity once so previews need neither a histogram nor an adaptation pass
    constexpr float unity = 1.0f;
    ogfx::BufferDesc buffer_desc{};
    buffer_desc.size = sizeof(unity);
    buffer_desc.usage = ogfx::BufferUsage::Storage;
    buffer_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;
    const auto exposure_buffer = rg.create_resource<ogfx::Buffer>(buffer_desc);
    rg.get_resource(exposure_buffer)->write({.data = &unity, .size = sizeof(unity)});

    omega::ToneMappingFeatureDesc tone_desc{.input_image = m_pbr_opaque_feature->out_image(),
                                            .input_image_view = m_pbr_opaque_feature->out_image_view(),
                                            .exposure_buffer = exposure_buffer,
                                            .graphics = desc.graphics,
                                            .exposure = preview_exposure,
                                            .additional_output_usage = ogfx::ImageUsage::TransferSrc};
    m_tone_mapping = &add_feature<omega::ToneMappingFeature>(tone_desc, "Preview Tone Mapping");

    setup_preview();
}

bool PbrPreviewPipeline::configure_scene(const PreviewScene& scene)
{
    m_items.clear();
    auto& assets = m_graphics->assets();

    std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>> items;
    items.reserve(scene.items.size());

    using Handle = omega::MaterialHandle<omega::PbrOpaqueMaterial>;
    for (const auto& item : scene.items)
    {
        const auto* metadata = assets.metadata(item.mesh);
        if (!metadata || !metadata->vertex_count ||
            !omega::same_layout(metadata->vertex_input, omega::standard_vertex_layout()))
            return false;

        Handle material = m_default_material;
        if (item.material)
        {
            if (item.material->type != typeid(Handle))
                return false;

            material = {item.material->index, item.material->generation};
        }

        if (!assets.get(material))
            return false;

        items.push_back({item.mesh, material, item.model});
    }

    m_items = std::move(items);
    return true;
}

bool PbrPreviewPipeline::prepare_scene(omega::AssetUsageContext& usage, omega::AssetPriority priority)
{
    m_pbr_opaque_feature->begin_prepare();
    auto& assets = m_graphics->assets();
    const omega::AssetRequest request{priority, false};
    omega::GraphicsAssetSystem::MaterialBatch materials(assets, usage, request);
    const auto layout = omega::standard_vertex_layout();
    for (const auto& item : m_items)
    {
        const auto* metadata = assets.metadata(item.mesh);
        if (!metadata || !omega::same_layout(metadata->vertex_input, layout))
            continue;

        const auto mesh = assets.acquire(item.mesh, usage, request);
        const auto& material = materials.acquire(item.material);
        if (mesh)
            m_pbr_opaque_feature->prepare_draw(usage, *mesh.view, item.model, material);
    }

    return m_pbr_opaque_feature->prepared_draw_count() == m_items.size();
}

ogfx::Format PbrPreviewPipeline::output_format() const
{
    return ogfx::Format::RGBA16_FLOAT;
}

orendergraph::ResourceHandle<ogfx::Image> PbrPreviewPipeline::out_image() const
{
    return m_tone_mapping->out_image();
}

orendergraph::ResourceHandle<ogfx::ImageView> PbrPreviewPipeline::out_image_view() const
{
    return m_tone_mapping->out_image_view();
}

} // namespace omega_editor
