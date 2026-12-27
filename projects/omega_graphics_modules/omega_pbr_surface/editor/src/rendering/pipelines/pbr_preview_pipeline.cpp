#include <omega_pbr_surface_editor/rendering/pipelines/pbr_preview_pipeline.hpp>

#include <omega_pbr_surface_editor/rendering/static_light_data_feature.hpp>
#include <omega_pbr_surface_editor/rendering/empty_shadow_data_feature.hpp>
#include <omega_pbr_surface_editor/rendering/constant_cubemap_feature.hpp>
#include <omega_ibl/features/environment/brdf_lut_gen.hpp>
#include <omega_pbr_surface/features/geometry/pbr_opaque_feature.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>
#include <omega_graphics/mesh/vertex.hpp>

#include <cmath>
#include <utility>

namespace omega_editor
{

void PbrPreviewPipeline::setup(PbrPreviewPipelineDesc& desc)
{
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
    directional.light.intensity = 6.0f;

    // Rotate -45 degrees around the X axis
    constexpr float angle = -0.7853981634f;

    const float c = std::cos(angle);
    const float s = std::sin(angle);

    directional.m2w[1] = omega::Vector4(0.0f, c, s, 0.0f);
    directional.m2w[2] = omega::Vector4(0.0f, -s, c, 0.0f);

    light_desc.directional_lights.push_back(directional);

    auto* light_data_feature = &add_feature<StaticLightDataFeature>(light_desc, "Static Light Data");

    EmptyShadowDataFeatureDesc shadow_desc{light_data_feature->light_counts(0)};

    auto* shadow_data_feature = &add_feature<EmptyShadowDataFeature>(shadow_desc, "Empty Shadow Data");

    // Diffuse irradiance
    ConstantCubemapFeatureDesc irradiance_desc{};
    irradiance_desc.color = {0.35f, 0.35f, 0.35f};

    auto* irradiance_map = &add_feature<ConstantCubemapFeature>(irradiance_desc, "Fallback Irradiance");

    // Specular environment
    ConstantCubemapFeatureDesc environment_desc{};
    environment_desc.color = {0.35f, 0.35f, 0.35f};

    auto* environment_map = &add_feature<ConstantCubemapFeature>(environment_desc, "Fallback Environment");

    // BRDF integration
    omega::BrdfLutGenDesc brdf_lut_desc{};

    auto* brdf_lut_gen = &add_feature<omega::BrdfLutGen>(brdf_lut_desc, "BRDF LUT Gen.");

    omega::PbrOpaqueRenderFeatureDesc pbr_desc{
        .irradiance_map = irradiance_map->out_image(),
        .irradiance_map_view = irradiance_map->out_image_view(),

        .environment_map = environment_map->out_image(),
        .environment_map_view = environment_map->out_image_view(),

        .brdf_lut = brdf_lut_gen->brdf_lut(),
        .brdf_lut_view = brdf_lut_gen->brdf_lut_view(),

        .lights = *light_data_feature,
        .shadows = *shadow_data_feature,
        .graphics = desc.graphics,

        .frame_index = [&graphics = desc.graphics]() { return graphics.current_frame(); },

        .extent = [this]() { return extent(); },

        .view = [this]() { return view(); },

        .view_pose = [this]() { return view_pose(); },

        .render_items = [this](std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>>& items)
        { items.insert(items.end(), m_items.begin(), m_items.end()); },

        .clear_color = {0.0f, 0.0f, 0.0f, 0.0f}};

    m_pbr_opaque_feature = &add_feature<omega::PbrOpaqueRenderFeature>(pbr_desc, "PBR Opaque");

    auto& rg = render_graph();

    rg.add_explicit_dependency(light_data_feature->node(), m_pbr_opaque_feature->node());

    rg.add_explicit_dependency(shadow_data_feature->node(), m_pbr_opaque_feature->node());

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
    m_pbr_opaque_feature->prepare(usage, {priority, false});
    return m_pbr_opaque_feature->prepared_draw_count() == m_items.size();
}

ogfx::Format PbrPreviewPipeline::output_format() const
{
    return ogfx::Format::RGBA16_FLOAT;
}

orendergraph::ResourceHandle<ogfx::Image> PbrPreviewPipeline::out_image() const
{
    return m_pbr_opaque_feature->out_image();
}

orendergraph::ResourceHandle<ogfx::ImageView> PbrPreviewPipeline::out_image_view() const
{
    return m_pbr_opaque_feature->out_image_view();
}

} // namespace omega_editor
