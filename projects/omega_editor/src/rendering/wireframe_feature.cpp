#include <omega_editor/rendering/wireframe_feature.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/render_view_utils.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_graphics/renderable/renderable.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_scene/transform/transform_system.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/device.hpp>

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <utility>

namespace omega_editor
{
namespace
{
struct DrawConstants
{
    omega::Matrix4 model;
    omega::Matrix4 view_projection;
};
static_assert(sizeof(DrawConstants) == 128);
} // namespace

WireframeRenderFeature::WireframeRenderFeature(const omega::ScenePipelineDesc& desc) : m_desc(desc) {}

omega::RenderExtent WireframeRenderFeature::resolve_extent() const
{
    const auto& swapchain = m_desc.graphics.swapchain();
    const omega::RenderExtent extent{swapchain.width(), swapchain.height()};
    if (!extent.is_valid())
        throw std::runtime_error("Invalid Wireframe render extent");
    return extent;
}

void WireframeRenderFeature::create_output_resources(orendergraph::RenderGraph& rg)
{
    const auto create =
        [&](omega::ScenePipelineImage& output, ogfx::Format format, ogfx::ImageUsage usage, ogfx::ImageAspect aspect)
    {
        ogfx::ImageDesc image{};
        image.width = m_extent.width;
        image.height = m_extent.height;
        image.format = format;
        image.usage = usage;

        if (!output.image.is_valid())
            output.image = rg.create_resource<ogfx::Image>(image);
        else if (!rg.replace_resource<ogfx::Image>(output.image, image))
            throw std::runtime_error("Failed to recreate Wireframe image");
        else
            rg.reset_resource_state(output.image);

        ogfx::ImageViewDesc view{};
        view.image = rg.get_resource(output.image);
        view.aspect = aspect;
        if (!output.view.is_valid())
            output.view = rg.create_resource<ogfx::ImageView>(view);
        else if (!rg.replace_resource<ogfx::ImageView>(output.view, view))
            throw std::runtime_error("Failed to recreate Wireframe image view");
        else
            rg.reset_resource_state(output.view);
    };

    create(m_color, ogfx::Format::RGBA8_UNORM,
           ogfx::ImageUsage::ColorAttachment | ogfx::ImageUsage::Storage | ogfx::ImageUsage::TransferSrc |
               ogfx::ImageUsage::Sampled,
           ogfx::ImageAspect::Color);
    create(m_depth, ogfx::Format::D32_FLOAT, ogfx::ImageUsage::DepthStencil | ogfx::ImageUsage::Sampled,
           ogfx::ImageAspect::Depth);
}

void WireframeRenderFeature::build(orenderer::RenderFeatureContext& ctx)
{
    if (!ogfx::has_flag(m_desc.graphics.device().enabled_features(), ogfx::DeviceFeature::NonSolidFill))
        throw std::runtime_error("Wireframe requires non-solid polygon fill");

    auto& rg = ctx.render_graph();
    m_extent = resolve_extent();
    create_output_resources(rg);
    m_node = rg.add_node<orendergraph::RasterContext>(
        "Wireframe", [this](orendergraph::RenderGraph& graph, orendergraph::RasterContext::Desc& desc)
        { describe_pipeline(graph, desc); });
    m_node->set_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::RasterContext>&) { execute(graph, cmd); });
}

void WireframeRenderFeature::describe_extent(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    ogfx::FramebufferDesc framebuffer{};
    framebuffer.attachments = {rg.get_resource(m_color.view), rg.get_resource(m_depth.view)};
    framebuffer.width = m_extent.width;
    framebuffer.height = m_extent.height;
    desc.framebuffers_desc = {framebuffer};

    ogfx::Viewport viewport{};
    viewport.width = static_cast<float>(m_extent.width);
    viewport.height = static_cast<float>(m_extent.height);
    viewport.max_depth = 1.0f;
    desc.viewport.viewports = {viewport};
    ogfx::Scissor scissor{};
    scissor.width = m_extent.width;
    scissor.height = m_extent.height;
    desc.viewport.scissors = {scissor};
    desc.width = m_extent.width;
    desc.height = m_extent.height;
}

void WireframeRenderFeature::describe_pipeline(orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
{
    rg.write(m_color.image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}, ogfx::ImageState::RenderTarget,
             true);
    rg.write(m_depth.image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth}, ogfx::ImageState::DepthStencil,
             true);

    ogfx::RenderPassAttachmentDesc color{};
    color.format = ogfx::Format::RGBA8_UNORM;
    color.load_op = ogfx::LoadOp::Clear;
    color.store_op = ogfx::StoreOp::Store;
    color.initial_state = ogfx::ImageState::RenderTarget;
    color.final_state = ogfx::ImageState::RenderTarget;
    color.image_aspect = ogfx::ImageAspect::Color;

    ogfx::RenderPassAttachmentDesc depth{};
    depth.format = ogfx::Format::D32_FLOAT;
    depth.load_op = ogfx::LoadOp::Clear;
    depth.store_op = ogfx::StoreOp::Store;
    depth.initial_state = ogfx::ImageState::DepthStencil;
    depth.final_state = ogfx::ImageState::DepthStencil;
    depth.image_aspect = ogfx::ImageAspect::Depth;
    desc.render_pass_desc.attachments = {color, depth};

    const std::filesystem::path shader_dir = "shaders";
    ogfx::ShaderDesc vertex{};
    vertex.stage = ogfx::ShaderStage::Vertex;
    vertex.entry_point = "VSMain";
    vertex.bytecode = load_shader(shader_dir / ("wireframe/wireframe.vert." OGRAPHICS_SHADER_FORMAT));
    desc.vertex_shader_desc = vertex;

    ogfx::ShaderDesc fragment{};
    fragment.stage = ogfx::ShaderStage::Fragment;
    fragment.entry_point = "PSMain";
    fragment.bytecode = load_shader(shader_dir / ("wireframe/wireframe.frag." OGRAPHICS_SHADER_FORMAT));
    desc.fragment_shader_desc = fragment;

    ogfx::InlineConstantRange constants{};
    constants.offset = 0;
    constants.size = sizeof(DrawConstants);
    constants.stages = ogfx::ShaderStageFlags::Vertex;
    desc.inline_constants_ranges = {constants};

    desc.vertex_input = omega::position_vertex_layout(omega::standard_vertex_layout()).value();
    desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;
    desc.input_assembly.primitive_restart_enable = false;
    desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;
    desc.rasterization.cull_mode = ogfx::CullMode::None;
    desc.rasterization.front_face = ogfx::FrontFace::CounterClockwise;
    desc.multisampling.rasterization_samples = ogfx::SampleCount::Count1;
    desc.depth_stencil.depth_test_enable = true;
    desc.depth_stencil.depth_write_enable = true;
    desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Less;
    desc.depth_stencil.stencil_test_enable = false;
    ogfx::ColorBlendAttachmentDesc blend{};
    blend.blend_enable = false;
    blend.write_mask = ogfx::ColorComponent::None;
    desc.color_blend.attachments = {blend};
    desc.viewport.dynamic_viewport = false;
    desc.viewport.dynamic_scissor = false;
    desc.clear_values = {{.type = ogfx::ClearValueType::Color, .color = {0.12f, 0.13f, 0.15f, 1.0f}},
                         {.type = ogfx::ClearValueType::DepthStencil, .depth = 1.0f, .stencil = 0}};
    describe_extent(rg, desc);
}

void WireframeRenderFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    const auto extent = resolve_extent();
    if (extent == m_extent)
        return;

    auto& rg = ctx.render_graph();
    for (const auto& variant : m_variants)
        rg.release_object(variant.pipeline);
    m_variants.clear();

    m_extent = extent;
    create_output_resources(rg);
    auto& raster = m_node->context();
    auto& desc = m_node->descriptor();
    describe_extent(rg, desc);
    raster.create_framebuffers(rg, desc);
    raster.create_pipeline(rg, desc);
}

void WireframeRenderFeature::update(const omega::SceneFrameContext& frame)
{
    m_desc.camera = frame.camera;
    m_desc.camera_type = frame.camera_type;
}

omega::ScenePipelineOutput WireframeRenderFeature::output() const
{
    return {m_color, m_depth};
}

void WireframeRenderFeature::prepare(omega::AssetUsageContext& usage)
{
    m_prepared.clear();
    auto& assets = m_desc.graphics.assets();
    const auto& components = m_desc.components;
    const auto prepare_mesh = [&](const omega::Renderable& renderable, const omega::Matrix4& model)
    {
        const auto* metadata = assets.metadata(renderable.mesh);
        if (!metadata)
            return;
        auto input = omega::position_vertex_layout(metadata->vertex_input);
        if (!input)
            return;

        const auto mesh = assets.acquire(renderable.mesh, usage,
                                         {.priority = omega::AssetPriority::Interactive, .allow_fallback = false});
        if (!mesh || !mesh.view->is_valid())
            return;
        m_prepared.push_back({*mesh.view, model, std::move(*input)});
    };

    // Include every registered renderable base, independently of material type
    for (omega::Entity entity : components.entities_with<omega::Transform>())
    {
        const auto derived = components.get_derived<omega::Renderable>(entity);
        const auto* direct = components.get<omega::Renderable>(entity);
        if (!direct && derived.empty())
            continue;
        const omega::Matrix4 model = m_desc.transforms.get_world_matrix(entity);
        if (direct && std::find(derived.begin(), derived.end(), direct) == derived.end())
            prepare_mesh(*direct, model);
        for (const omega::Renderable* renderable : derived)
            prepare_mesh(*renderable, model);
    }
}

ogfx::GraphicsPipeline* WireframeRenderFeature::get_pipeline(orendergraph::RenderGraph& rg,
                                                             const ogfx::VertexInputStateDesc& input, bool wireframe)
{
    auto& context = m_node->context();
    const auto& desc = m_node->descriptor();
    if (!wireframe && omega::same_layout(desc.vertex_input, input))
        return context.pipeline;
    for (const auto& variant : m_variants)
        if (variant.wireframe == wireframe && omega::same_layout(variant.vertex_input, input))
            return variant.pipeline;

    auto pipeline_desc = context.describe_pipeline(desc);
    pipeline_desc.vertex_input = input;
    if (wireframe)
    {
        pipeline_desc.rasterization.polygon_mode = ogfx::PolygonMode::Line;
        pipeline_desc.rasterization.line_width = 1.0f;
        pipeline_desc.rasterization.depth_bias_enable = true;
        pipeline_desc.rasterization.depth_bias_constant_factor = -1.0f;
        pipeline_desc.depth_stencil.depth_write_enable = false;
        pipeline_desc.depth_stencil.depth_compare_op = ogfx::CompareOp::LessOrEqual;
        pipeline_desc.color_blend.attachments[0].write_mask = ogfx::ColorComponent::All;

        if (ogfx::has_flag(m_desc.graphics.device().enabled_features(), ogfx::DeviceFeature::SmoothLines))
        {
            pipeline_desc.rasterization.line_rasterization_mode = ogfx::LineRasterizationMode::RectangularSmooth;
            auto& blend = pipeline_desc.color_blend.attachments[0];
            blend.blend_enable = true;
            blend.source_color_factor = ogfx::BlendFactor::SourceAlpha;
            blend.destination_color_factor = ogfx::BlendFactor::OneMinusSourceAlpha;
            blend.color_op = ogfx::BlendOp::Add;
            blend.source_alpha_factor = ogfx::BlendFactor::Zero;
            blend.destination_alpha_factor = ogfx::BlendFactor::One;
            blend.alpha_op = ogfx::BlendOp::Add;
        }
    }
    auto* pipeline = rg.get_or_create_object<ogfx::GraphicsPipeline>(pipeline_desc);
    m_variants.push_back({input, wireframe, pipeline});
    return pipeline;
}

void WireframeRenderFeature::execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    // Fill scene depth first so hidden edges and selection overlays respect occlusion
    draw_pass(rg, cmd, false);
    draw_pass(rg, cmd, true);
}

void WireframeRenderFeature::draw_pass(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, bool wireframe)
{
    auto& context = m_node->context();
    DrawConstants constants{};
    constants.view_projection =
        omega::make_render_view(m_desc.camera, m_desc.camera_type, m_desc.cameras).view_projection;
    ogfx::InlineConstantsInfo push{};
    push.layout = context.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Vertex;
    push.offset = 0;
    push.size = sizeof(constants);
    push.data = &constants;

    ogfx::GraphicsPipeline* bound = nullptr;
    for (const auto& item : m_prepared)
    {
        const auto& mesh = item.mesh;
        const auto position_binding = item.vertex_input.bindings.front().binding;
        const auto vertex =
            std::find_if(mesh.vertex_bindings.begin(), mesh.vertex_bindings.end(),
                         [position_binding](const auto& binding) { return binding.binding == position_binding; });
        if (vertex == mesh.vertex_bindings.end() || !vertex->buffer)
            continue;

        auto* pipeline = get_pipeline(rg, item.vertex_input, wireframe);
        if (pipeline != bound)
        {
            ogfx::PipelineBindInfo bind{};
            bind.pipeline = pipeline;
            cmd.bind_pipeline(bind);
            bound = pipeline;
        }
        constants.model = item.model;
        cmd.set_inline_constants(push);

        ogfx::VertexBufferBindInfo vb{};
        vb.buffer = vertex->buffer;
        vb.binding = vertex->binding;
        vb.offset = vertex->offset;
        cmd.bind_vertex_buffer(vb);

        if (mesh.is_indexed())
        {
            ogfx::IndexBufferBindInfo ib{};
            ib.buffer = mesh.index_buffer;
            ib.offset = mesh.index_offset;
            ib.index_type = mesh.index_type;
            cmd.bind_index_buffer(ib);
            ogfx::DrawIndexedInfo draw{};
            draw.index_count = mesh.index_count;
            cmd.draw_indexed(draw);
        }
        else
        {
            ogfx::DrawInfo draw{};
            draw.vertex_count = mesh.vertex_count;
            cmd.draw(draw);
        }
    }
}

} // namespace omega_editor
