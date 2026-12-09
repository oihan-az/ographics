#include <omega_editor/rendering/preview_pipeline.hpp>

#include <omega/material/materials/opaque_material_gpu_traits.hpp>
#include <omega/core/math/angle.hpp>

#include <ogfx/commands/transfer_commands.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/command_buffer.hpp>

namespace omega_editor
{

void PreviewPipeline::setup(PreviewPipelineDesc& desc)
{
    m_material_usage = &desc.material_usage;
    m_mesh = desc.graphics.sphere_mesh();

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

    m_light_data_feature = &add_feature<StaticLightDataFeature>(light_desc, "Static Light Data");

    EmptyShadowDataFeatureDesc shadow_desc{m_light_data_feature->light_counts(0)};

    m_shadow_data_feature = &add_feature<EmptyShadowDataFeature>(shadow_desc, "Empty Shadow Data");

    omega::MaterialDataFeatureDesc material_data_desc{desc.graphics, desc.material_usage};

    m_material_data_feature = &add_feature<PreviewMaterialDataFeature>(material_data_desc, "Material Data Sync");

    // Diffuse irradiance
    ConstantCubemapFeatureDesc irradiance_desc{};
    irradiance_desc.color = {0.35f, 0.35f, 0.35f};

    m_irradiance_map = &add_feature<ConstantCubemapFeature>(irradiance_desc, "Fallback Irradiance");

    // Specular environment
    ConstantCubemapFeatureDesc environment_desc{};
    environment_desc.color = {0.35f, 0.35f, 0.35f};

    m_environment_map = &add_feature<ConstantCubemapFeature>(environment_desc, "Fallback Environment");

    // BRDF integration
    omega::BrdfLutGenDesc brdf_lut_desc{};

    m_brdf_lut_gen = &add_feature<omega::BrdfLutGen>(brdf_lut_desc, "BRDF LUT Gen.");

    setup_camera();

    omega::PbrOpaqueRenderFeatureDesc pbr_desc{
        .irradiance_map = m_irradiance_map->out_image(),
        .irradiance_map_view = m_irradiance_map->out_image_view(),

        .environment_map = m_environment_map->out_image(),
        .environment_map_view = m_environment_map->out_image_view(),

        .brdf_lut = m_brdf_lut_gen->brdf_lut(),
        .brdf_lut_view = m_brdf_lut_gen->brdf_lut_view(),

        .lights = *m_light_data_feature,
        .shadows = *m_shadow_data_feature,
        .materials = *m_material_data_feature,

        .gpu_meshes = desc.graphics.gpu_meshes(),
        .material_system = desc.graphics.materials(),

        .frame_index = [&graphics = desc.graphics]() { return graphics.current_frame(); },

        .extent = [this]() { return m_extent; },

        .view = [this]() { return m_view; },

        .view_pose = [this]() { return m_view_pose; },

        .render_items =
            [this, &graphics = desc.graphics](std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>>& items)
        {
            m_has_render_item = false;

            if (!m_mesh.is_valid() || !m_material.is_valid())
                return;

            if (!graphics.gpu_meshes().is_resident(m_mesh))
                return;

            if (!graphics.gpu_meshes().get_draw_data(m_mesh).is_valid())
                return;

            const uint32_t frame_index = graphics.current_frame();

            const auto* material = graphics.materials().get(m_material);

            if (!material)
                return;

            if (!m_material_data_feature->is_ready(frame_index, m_material))
                return;

            if (!m_material_data_feature->is_ready(frame_index, material->opaque_material))
                return;

            items.push_back({m_mesh, m_material, omega::Matrix4{1.0f}});

            m_has_render_item = true;
        },

        .clear_color = {0.0f, 0.0f, 0.0f, 0.0f}
    };

    m_pbr_opaque_feature = &add_feature<omega::PbrOpaqueRenderFeature>(pbr_desc, "PBR Opaque");

    auto& rg = render_graph();

    rg.add_explicit_dependency(m_light_data_feature->node(), m_pbr_opaque_feature->node());

    rg.add_explicit_dependency(m_shadow_data_feature->node(), m_pbr_opaque_feature->node());

    rg.add_explicit_dependency(m_material_data_feature->node(), m_pbr_opaque_feature->node());

    add_copy_node();
}

void PreviewPipeline::set_material(omega::MaterialHandle<omega::PbrOpaqueMaterial> material)
{
    if (m_material == material)
        return;

    if (material.is_valid())
        m_material_usage->retain_root(material);

    if (m_material.is_valid())
        m_material_usage->release_root(m_material);

    m_material = material;
}

void PreviewPipeline::setup_camera()
{
    constexpr float distance = 3.0f;

    constexpr float near_plane = 0.1f;
    constexpr float far_plane = 10.0f;

    const float fov = omega::radians(45.0f);

    const float aspect = static_cast<float>(m_extent.width) / static_cast<float>(m_extent.height);

    const float f = 1.0f / std::tan(fov * 0.5f);

    omega::Matrix4 projection{0.0f};

    projection[0][0] = f / aspect;
    projection[1][1] = -f;
    projection[2][2] = far_plane / (near_plane - far_plane);
    projection[2][3] = -1.0f;
    projection[3][2] = (near_plane * far_plane) / (near_plane - far_plane);

    omega::Matrix4 view{1.0f};

    view[3][2] = -distance;

    m_view.view_projection = projection * view;

    m_view_pose.position = {0.0f, 0.0f, distance};
    m_view_pose.forward = {0.0f, 0.0f, -1.0f};
}

void PreviewPipeline::set_mesh(omega::MeshHandle mesh)
{
    m_mesh = mesh;
}

orendergraph::ResourceHandle<ogfx::Image> PreviewPipeline::out_image() const
{
    return m_pbr_opaque_feature->out_image();
}

orendergraph::ResourceHandle<ogfx::ImageView> PreviewPipeline::out_image_view() const
{
    return m_pbr_opaque_feature->out_image_view();
}

void PreviewPipeline::add_copy_node()
{
    auto& rg = render_graph();

    auto* node = rg.add_node<orendergraph::ResourceSetContext>
    (
        "Preview Copy",
        [this](orendergraph::RenderGraph& graph, orendergraph::ResourceSetContext::Desc&)
        {
            graph.read(
                out_image(),
                ogfx::ImageState::TransferSrc,
                {ogfx::ImageAspect::Color});
        }
    );

    node->set_execute
    (
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>&)
        {
            copy_output(graph, cmd);
        }
    );
}

void PreviewPipeline::copy_output(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    m_copy_recorded = false;

    if (!m_has_render_item || !m_copy_target)
        return;

    ogfx::ImageTransitionInfo transition{};
    transition.image = m_copy_target;
    transition.aspect = ogfx::ImageAspect::Color;
    transition.old_state = ogfx::ImageState::Undefined;
    transition.new_state = ogfx::ImageState::TransferDst;
    transition.base_mip_level = 0;
    transition.mip_level_count = 1;
    transition.base_array_layer = 0;
    transition.array_layer_count = 1;

    cmd.transition_image(transition);

    ogfx::ImageToImageCopyInfo copy{};
    copy.src_image = rg.get_resource(out_image());
    copy.dst_image = m_copy_target;

    copy.src_aspect = ogfx::ImageAspect::Color;
    copy.dst_aspect = ogfx::ImageAspect::Color;

    copy.src_mip_level = 0;
    copy.dst_mip_level = 0;
    copy.src_base_array_layer = 0;
    copy.dst_base_array_layer = 0;
    copy.array_layer_count = 1;

    copy.width = m_extent.width;
    copy.height = m_extent.height;
    copy.depth = 1;

    cmd.copy_image_to_image(copy);

    transition.old_state = ogfx::ImageState::TransferDst;
    transition.new_state = ogfx::ImageState::ShaderRead;

    cmd.transition_image(transition);

    m_copy_recorded = true;
}

void PreviewPipeline::set_copy_target(ogfx::Image* image)
{
    m_copy_target = image;
    m_copy_recorded = false;
}

bool PreviewPipeline::copy_recorded() const
{
    return m_copy_recorded;
}

omega::RenderExtent PreviewPipeline::extent() const
{
    return m_extent;
}

} // namespace omega_editor