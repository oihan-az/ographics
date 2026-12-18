#include <omega_editor/rendering/preview_pipeline.hpp>

#include <omega/core/math/angle.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/commands/transfer_commands.hpp>

#include <cmath>

namespace omega_editor
{

void PreviewPipeline::setup_preview()
{
    setup_camera();
    add_copy_node();
}

bool PreviewPipeline::set_scene(const PreviewScene& scene)
{
    m_scene_ready = false;
    m_copy_recorded = false;
    m_scene_configured = !scene.items.empty() && configure_scene(scene);
    return m_scene_configured;
}

void PreviewPipeline::prepare(omega::AssetUsageContext& usage)
{
    prepare_preview(usage, omega::AssetPriority::Interactive);
}

bool PreviewPipeline::prepare_preview(omega::AssetUsageContext& usage, omega::AssetPriority priority)
{
    m_scene_ready = m_scene_configured && prepare_scene(usage, priority);
    return m_scene_ready;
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

    if (!m_scene_ready || !m_copy_target)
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
