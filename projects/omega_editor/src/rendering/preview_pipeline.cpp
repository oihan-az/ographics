#include <omega/graphics/graphics_system.hpp>
#include <omega_editor/rendering/model_preview.hpp>
#include <omega_editor/rendering/preview_pipeline.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/material/materials/opaque_material_gpu_traits.hpp>
#include <omega/mesh/vertex.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/commands/transfer_commands.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <type_traits>

namespace omega_editor
{

namespace
{

std::optional<omega::Matrix4> make_preview_normalization(const omega::MeshBounds& bounds)
{
    const auto& minimum = bounds.minimum;
    const auto& maximum = bounds.maximum;

    std::array<double, 3> center{};
    std::array<double, 3> half_extent{};

    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        center[axis] = (minimum[axis] + maximum[axis]) * 0.5;

        half_extent[axis] = (maximum[axis] - minimum[axis]) * 0.5;
    }

    // Radius of the sphere enclosing the bounding box
    const double radius = std::hypot(half_extent[0], half_extent[1], half_extent[2]);

    if (!std::isfinite(radius) || radius <= 0.0)
        return std::nullopt;

    constexpr double target_radius = 0.95;

    const double scale = target_radius / radius;

    if (!std::isfinite(scale) || scale > std::numeric_limits<float>::max() || static_cast<float>(scale) <= 0.0f)
    {
        return std::nullopt;
    }

    omega::Matrix4 normalization{1.0f};

    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        const double translation = -center[axis] * scale;

        if (!std::isfinite(translation) || std::abs(translation) > std::numeric_limits<float>::max())
        {
            return std::nullopt;
        }

        normalization[axis][axis] = static_cast<float>(scale);

        normalization[3][axis] = static_cast<float>(translation);
    }

    // Three-quarter view
    const float yaw_angle = omega::radians(35.0f);
    const float pitch_angle = omega::radians(20.0f);

    const float cy = std::cos(yaw_angle);
    const float sy = std::sin(yaw_angle);

    const float cx = std::cos(pitch_angle);
    const float sx = std::sin(pitch_angle);

    omega::Matrix4 yaw{1.0f};

    yaw[0][0] = cy;
    yaw[0][2] = -sy;
    yaw[2][0] = sy;
    yaw[2][2] = cy;

    omega::Matrix4 pitch{1.0f};

    pitch[1][1] = cx;
    pitch[1][2] = sx;
    pitch[2][1] = -sx;
    pitch[2][2] = cx;

    return pitch * yaw * normalization;
}

} // namespace

void PreviewPipeline::setup(PreviewPipelineDesc& desc)
{
    m_graphics = &desc.graphics;

    m_sphere_mesh = desc.graphics.sphere_mesh();

    m_mesh = m_sphere_mesh;
    m_model = omega::Matrix4{1.0f};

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
        .graphics = desc.graphics,

        .frame_index = [&graphics = desc.graphics]() { return graphics.current_frame(); },

        .extent = [this]() { return m_extent; },

        .view = [this]() { return m_view; },

        .view_pose = [this]() { return m_view_pose; },

        .render_items =
            [this](std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>>& items)
        {
            if (!m_model_items.empty())
            {
                items.insert(items.end(), m_model_items.begin(), m_model_items.end());

                return;
            }

            if (m_mesh.is_valid() && m_material.is_valid())
            {
                items.push_back({m_mesh, m_material, m_model});
            }
        },

        .clear_color = {0.0f, 0.0f, 0.0f, 0.0f}};

    m_pbr_opaque_feature = &add_feature<omega::PbrOpaqueRenderFeature>(pbr_desc, "PBR Opaque");

    auto& rg = render_graph();

    rg.add_explicit_dependency(m_light_data_feature->node(), m_pbr_opaque_feature->node());

    rg.add_explicit_dependency(m_shadow_data_feature->node(), m_pbr_opaque_feature->node());

    add_copy_node();
}

void PreviewPipeline::set_material(omega::MaterialHandle<omega::PbrOpaqueMaterial> material)
{
    m_material = material;
}

void PreviewPipeline::set_material_preview(omega::MaterialHandle<omega::PbrOpaqueMaterial> material)
{
    set_mesh(m_sphere_mesh);

    set_material(material);
}

bool PreviewPipeline::supports_mesh_preview(omega::MeshHandle mesh) const
{
    const auto* data = m_graphics ? m_graphics->assets().metadata(mesh) : nullptr;
    return data && data->bounds && data->vertex_count &&
           omega::same_layout(data->vertex_input, omega::standard_vertex_layout());
}

bool PreviewPipeline::set_mesh_preview(omega::MeshHandle mesh)
{
    if (!supports_mesh_preview(mesh))
        return false;

    const auto* metadata = m_graphics->assets().metadata(mesh);
    const auto model = make_preview_normalization(*metadata->bounds);
    if (!model)
        return false;

    m_model_items.clear();

    m_mesh = mesh;

    m_model = *model;

    return true;
}

void PreviewPipeline::prepare(omega::AssetUsageContext& usage)
{
    prepare_preview(usage, omega::AssetPriority::Interactive);
}

bool PreviewPipeline::prepare_preview(omega::AssetUsageContext& usage, omega::AssetPriority priority)
{
    m_pbr_opaque_feature->prepare(usage, {priority, false});

    const size_t expected_draws = m_model_items.empty() ? 1 : m_model_items.size();
    m_has_render_item = m_pbr_opaque_feature->prepared_draw_count() == expected_draws;

    return m_has_render_item;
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
    m_model_items.clear();

    m_mesh = mesh;

    m_model = omega::Matrix4{1.0f};
}

bool PreviewPipeline::set_model_preview(const omega::LoadedModel& model)
{
    if (!m_graphics)
        return false;

    auto preview = build_model_preview(model, m_graphics->assets());
    if (!preview)
        return false;

    const auto normalization = make_preview_normalization(preview->bounds);

    if (!normalization)
        return false;

    std::vector<omega::RenderItem<omega::PbrOpaqueMaterial>> items;
    items.reserve(preview->items.size());
    for (const auto& item : preview->items)
    {
        using Handle = omega::MaterialHandle<omega::PbrOpaqueMaterial>;
        if (item.material.type != typeid(Handle) || !supports_mesh_preview(item.mesh))
            return false;

        const Handle material{item.material.index, item.material.generation};
        if (!m_graphics->assets().get(material))
            return false;

        items.push_back({item.mesh, material, *normalization * item.model});
    }

    m_model_items = std::move(items);

    return true;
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

    auto* node = rg.add_node<orendergraph::ResourceSetContext>(
        "Preview Copy", [this](orendergraph::RenderGraph& graph, orendergraph::ResourceSetContext::Desc&)
        { graph.read(out_image(), ogfx::ImageState::TransferSrc, {ogfx::ImageAspect::Color}); });

    node->set_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                             orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>&)
                      { copy_output(graph, cmd); });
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
