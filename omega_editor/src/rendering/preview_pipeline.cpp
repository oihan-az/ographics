#include <omega_editor/rendering/preview_pipeline.hpp>

#include <omega/material/materials/opaque_material_gpu_traits.hpp>
#include <omega/core/math/angle.hpp>
#include <omega/mesh/mesh_system.hpp>
#include <omega/mesh/vertex.hpp>

#include <ogfx/commands/transfer_commands.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/command_buffer.hpp>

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

std::optional<omega::Matrix4> make_mesh_preview_model(const omega::MeshSystem& meshes, omega::MeshHandle handle)
{
    static_assert(std::is_trivially_copyable_v<omega::Vertex>);

    const auto* mesh = meshes.get(handle);

    if (!mesh || mesh->vertex_count == 0)
        return std::nullopt;

    const auto* layout = meshes.vertex_layout(mesh->layout);
    const auto* group = meshes.layout_group(mesh->layout);

    if (!layout || !group)
        return std::nullopt;

    const auto* page = group->page(mesh->allocation.page_index);

    if (!page)
        return std::nullopt;

    const auto& allocation = mesh->allocation.allocation;

    // Standard interleaved vertex stream.
    if (layout->desc.bindings.size() != 1 || allocation.vertex_offsets.size() != 1)
    {
        return std::nullopt;
    }

    const uint64_t stride = layout->desc.bindings[0].stride;

    if (stride != sizeof(omega::Vertex))
        return std::nullopt;

    const uint64_t offset = uint64_t(allocation.vertex_offsets[0]) * stride;

    const uint64_t size = uint64_t(mesh->vertex_count) * stride;

    const auto& source = page->vertex_data(0);

    if (offset > source.size() || size > source.size() - offset)
    {
        return std::nullopt;
    }

    const double inf = std::numeric_limits<double>::infinity();

    std::array<double, 3> minimum{inf, inf, inf};

    std::array<double, 3> maximum{-inf, -inf, -inf};

    for (uint32_t i = 0; i < mesh->vertex_count; ++i)
    {
        omega::Vertex vertex{};

        std::memcpy(&vertex, source.data() + offset + uint64_t(i) * stride, sizeof(vertex));

        const std::array<double, 3> position{vertex.position.x, vertex.position.y, vertex.position.z};

        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            if (!std::isfinite(position[axis]))
                return std::nullopt;

            minimum[axis] = std::min(minimum[axis], position[axis]);

            maximum[axis] = std::max(maximum[axis], position[axis]);
        }
    }

    std::array<double, 3> center{};
    std::array<double, 3> half_extent{};

    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        center[axis] = (minimum[axis] + maximum[axis]) * 0.5;

        half_extent[axis] = (maximum[axis] - minimum[axis]) * 0.5;
    }

    // Radius of the sphere enclosing the bounding box.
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

    // Three-quarter view.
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

    m_material_usage = &desc.material_usage;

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

            items.push_back({m_mesh, m_material, m_model});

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

void PreviewPipeline::set_material_preview(omega::MaterialHandle<omega::PbrOpaqueMaterial> material)
{
    set_mesh(m_sphere_mesh);

    set_material(material);
}

bool PreviewPipeline::supports_mesh_preview(omega::MeshHandle mesh) const
{
    if (!m_graphics || !mesh.is_valid())
        return false;

    const auto& meshes = m_graphics->meshes();

    const auto* data = meshes.get(mesh);
    const auto* sphere = meshes.get(m_sphere_mesh);
    if (!data || !sphere || data->vertex_count == 0)
        return false;

    return data->layout.value == sphere->layout.value;
}

bool PreviewPipeline::set_mesh_preview(omega::MeshHandle mesh)
{
    if (!supports_mesh_preview(mesh))
        return false;

    if (m_framed_mesh != mesh)
    {
        const auto model = make_mesh_preview_model(m_graphics->meshes(), mesh);
        if (!model)
            return false;

        m_framed_mesh = mesh;

        m_framed_mesh_model = *model;
    }

    m_mesh = mesh;

    m_model = m_framed_mesh_model;

    return true;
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

    m_model = omega::Matrix4{1.0f};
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