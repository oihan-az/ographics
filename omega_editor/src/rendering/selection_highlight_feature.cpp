#include <omega_editor/rendering/highlight_draw_list.hpp>
#include <omega_editor/rendering/selection_highlight_feature.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega/loader/loader.hpp>

#include <omega/mesh/vertex.hpp>

#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/resource_allocator.hpp>
#include <ogfx/graphics_pipeline.hpp>

#include <cstddef>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <algorithm>

namespace omega_editor
{

namespace
{

constexpr uint32_t initial_vertex_capacity = 1024;

struct HighlightConstants
{
    omega::Matrix4 view_projection{1.0f};

    // XY: displayed viewport dimensions
    // Z: line thickness
    // W: opacity multiplier
    omega::Vector4 viewport_params{0.0f};

    // X: dash length
    // Y: gap length
    // Z: enable dashing
    // W: reserved
    omega::Vector4 dash_params{0.0f};
};

static_assert(sizeof(HighlightConstants) == 96);

struct SelectionMaskConstants
{
    omega::Matrix4 model{1.0f};
    omega::Matrix4 view_projection{1.0f};
};

static_assert(sizeof(SelectionMaskConstants) == 128);

struct OutlineConstants
{
    omega::Vector4 color{1.0f};

    omega::Vector4 viewport_params{0.0f};

    // X: dash length
    // Y: gap length
    // Z: enable occluded dashing
    // W: reserved
    omega::Vector4 dash_params{0.0f};

    uint32_t depth_mode = 0;
    uint32_t padding[3]{};
};

static_assert(sizeof(OutlineConstants) == 64);

constexpr uint32_t outline_workgroup_size = 8;

} // namespace

SelectionHighlightFeature::SelectionHighlightFeature(const SelectionHighlightFeatureDesc& desc) : m_desc(desc) {}

void SelectionHighlightFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    // Outline compute descriptors

    ogfx::DescriptorPoolDesc pool_desc{};

    pool_desc.max_sets = 1;

    pool_desc.sizes = {{ogfx::ResourceType::SampledTexture, 1}, {ogfx::ResourceType::StorageTexture, 1}};

    rg.get_resource_allocator().create_pool(pool_desc);

    // Resources

    create_frame_resources(rg);
    create_mask_resources(rg);

    // Nodes

    add_mask_node(rg);
    add_outline_node(rg);
    add_line_node(rg);

    create_line_pipeline_variants(rg);
}

void SelectionHighlightFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    const uint32_t frame_count = m_desc.graphics.max_frames_in_flight();

    m_frames.resize(frame_count);

    ogfx::BufferDesc buffer_desc{};
    buffer_desc.size = sizeof(HighlightVertex) * initial_vertex_capacity;
    buffer_desc.usage = ogfx::BufferUsage::Vertex;
    buffer_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    for (FrameResources& frame : m_frames)
    {
        if (!frame.line_vertices.create(rg, buffer_desc))
        {
            throw std::runtime_error("Failed to create highlight vertex buffer");
        }
    }
}

void SelectionHighlightFeature::describe_framebuffer(orendergraph::RenderGraph& rg,
                                                     orendergraph::RasterContext::Desc& desc,
                                                     orendergraph::ResourceHandle<ogfx::Image> color_image,
                                                     orendergraph::ResourceHandle<ogfx::ImageView> color_view)
{
    const ogfx::Image* color = rg.get_resource(color_image);

    const ogfx::Image* depth = rg.get_resource(m_desc.depth_image);

    if (color->width() != depth->width() || color->height() != depth->height())
    {
        throw std::runtime_error("Highlight color and depth dimensions do not match");
    }

    const uint32_t width = color->width();
    const uint32_t height = color->height();

    ogfx::FramebufferDesc framebuffer{};

    framebuffer.attachments = {rg.get_resource(color_view), rg.get_resource(m_desc.depth_image_view)};

    framebuffer.width = width;
    framebuffer.height = height;

    desc.framebuffers_desc = {framebuffer};

    // Viewport

    desc.viewport.dynamic_viewport = false;
    desc.viewport.dynamic_scissor = false;

    ogfx::Viewport viewport{};

    viewport.width = static_cast<float>(width);
    viewport.height = static_cast<float>(height);

    viewport.min_depth = 0.0f;
    viewport.max_depth = 1.0f;

    desc.viewport.viewports = {viewport};

    // Scissor

    ogfx::Scissor scissor{};

    scissor.width = width;
    scissor.height = height;

    desc.viewport.scissors = {scissor};

    desc.width = width;
    desc.height = height;
}

void SelectionHighlightFeature::describe_line_pipeline(orendergraph::RasterContext::Desc& desc)
{
    // Shaders

    const std::filesystem::path shader_dir = "shaders/highlight/";

    desc.vertex_shader_desc.stage = ogfx::ShaderStage::Vertex;

    desc.vertex_shader_desc.entry_point = "VSMain";

    desc.vertex_shader_desc.bytecode = load_shader(shader_dir / ("highlight_line.vert." OGRAPHICS_SHADER_FORMAT));

    desc.fragment_shader_desc.stage = ogfx::ShaderStage::Fragment;

    desc.fragment_shader_desc.entry_point = "PSMain";

    desc.fragment_shader_desc.bytecode = load_shader(shader_dir / ("highlight_line.frag." OGRAPHICS_SHADER_FORMAT));

    // Vertex input

    constexpr uint32_t vertex_size = static_cast<uint32_t>(sizeof(HighlightVertex));
    constexpr uint32_t position_offset = static_cast<uint32_t>(offsetof(HighlightVertex, position));
    constexpr uint32_t color_offset = static_cast<uint32_t>(offsetof(HighlightVertex, color));

    desc.vertex_input.bindings =
    {
        {
            .binding = 0,
            .stride = vertex_size * 2,
            .input_rate = ogfx::VertexInputRate::Instance
        }
    };
    
    desc.vertex_input.attributes =
    {
        // Start position
        {
            .location = 0,
            .binding = 0,
            .format = ogfx::Format::RGB32_FLOAT,
            .offset = position_offset
        },
    
        // Start color
        {
            .location = 1,
            .binding = 0,
            .format = ogfx::Format::RGBA32_FLOAT,
            .offset = color_offset
        },
    
        // End position
        {
            .location = 2,
            .binding = 0,
            .format = ogfx::Format::RGB32_FLOAT,
            .offset = vertex_size + position_offset
        },
    
        // End color
        {
            .location = 3,
            .binding = 0,
            .format = ogfx::Format::RGBA32_FLOAT,
            .offset = vertex_size + color_offset
        }
    };

    // Camera constants

    ogfx::InlineConstantRange constants_range{};
    constants_range.stages = ogfx::ShaderStageFlags::Vertex | ogfx::ShaderStageFlags::Fragment;
    constants_range.offset = 0;
    constants_range.size = sizeof(HighlightConstants);

    desc.inline_constants_ranges = {constants_range};

    // Input assembly

    desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;
    desc.input_assembly.primitive_restart_enable = false;

    // Rasterization

    desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;
    desc.rasterization.cull_mode = ogfx::CullMode::None;
    desc.rasterization.line_width = 1.0f;

    // Multisampling

    desc.multisampling.rasterization_samples = ogfx::SampleCount::Count1;

    // Depth

    desc.depth_stencil.depth_test_enable = true;
    desc.depth_stencil.depth_write_enable = false;
    desc.depth_stencil.depth_compare_op = ogfx::CompareOp::LessOrEqual;
    desc.depth_stencil.stencil_test_enable = false;

    // Color blending

    ogfx::ColorBlendAttachmentDesc blend{};
    blend.blend_enable = true;
    blend.source_color_factor = ogfx::BlendFactor::SourceAlpha;
    blend.destination_color_factor = ogfx::BlendFactor::OneMinusSourceAlpha;
    blend.color_op = ogfx::BlendOp::Add;
    blend.source_alpha_factor = ogfx::BlendFactor::One;
    blend.destination_alpha_factor = ogfx::BlendFactor::OneMinusSourceAlpha;
    blend.alpha_op = ogfx::BlendOp::Add;
    blend.write_mask = ogfx::ColorComponent::All;

    desc.color_blend.attachments = {blend};
}

void SelectionHighlightFeature::add_line_node(orendergraph::RenderGraph& rg)
{
    m_line_node = rg.add_node<orendergraph::RasterContext>(
        "Highlight Lines",

        [this](orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
        {
            // Scene color: preserve and modify the existing image

            rg.write(m_desc.color_image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color},
                     ogfx::ImageState::RenderTarget, true);

            // Scene depth: preserve depth values

            rg.read(m_desc.depth_image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth});

            // Declare the per-frame vertex buffer accesses

            for (FrameResources& frame : m_frames)
            {
                frame.vertex_read = &rg.read(frame.line_vertices.get_handle(), {ogfx::AccessFlags::VertexAttributeRead,
                                                                                ogfx::PipelineStage::VertexInput});
            }

            // Color attachment

            ogfx::RenderPassAttachmentDesc color{};
            color.format = ogfx::Format::RGBA8_UNORM;
            color.load_op = ogfx::LoadOp::Load;
            color.store_op = ogfx::StoreOp::Store;
            color.initial_state = ogfx::ImageState::RenderTarget;
            color.final_state = ogfx::ImageState::RenderTarget;
            color.image_aspect = ogfx::ImageAspect::Color;

            // Depth attachment

            ogfx::RenderPassAttachmentDesc depth{};
            depth.format = ogfx::Format::D32_FLOAT;
            depth.load_op = ogfx::LoadOp::Load;
            depth.store_op = ogfx::StoreOp::Store;
            depth.initial_state = ogfx::ImageState::DepthStencil;
            depth.final_state = ogfx::ImageState::DepthStencil;
            depth.image_aspect = ogfx::ImageAspect::Depth;

            desc.render_pass_desc.attachments = {color, depth};

            describe_framebuffer(rg, desc, m_desc.color_image, m_desc.color_image_view);

            describe_line_pipeline(desc);
        });

    m_line_node->set_prepare([this](orendergraph::RenderGraph& rg) { prepare_lines(rg); });

    m_line_node->set_execute([this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                    orendergraph::RenderGraphNode<orendergraph::RasterContext>& node)
                             { draw_lines(rg, cmd, node.context()); });
}

void SelectionHighlightFeature::prepare_lines(orendergraph::RenderGraph& rg)
{
    m_line_vertex_count = 0;

    const uint32_t frame_index = m_desc.graphics.current_frame();

    // Disable accesses to buffers belonging to other frames.

    for (FrameResources& frame : m_frames)
    {
        frame.vertex_read->set_active(false);
    }

    const auto& vertices = m_desc.draw_list.line_vertices();

    if (vertices.empty())
        return;

    if (vertices.size() > std::numeric_limits<uint32_t>::max())
    {
        throw std::runtime_error("Too many highlight vertices");
    }

    FrameResources& frame = m_frames[frame_index];

    const uint64_t required_size = static_cast<uint64_t>(vertices.size()) * sizeof(HighlightVertex);

    const uint64_t previous_capacity = frame.line_vertices.get_capacity();

    if (!frame.line_vertices.ensure_capacity(rg, required_size))
    {
        throw std::runtime_error("Failed to resize highlight vertex buffer");
    }

    if (previous_capacity != frame.line_vertices.get_capacity())
    {
        rg.reset_resource_state(frame.line_vertices.get_handle());
    }

    ogfx::Buffer* buffer = rg.get_resource(frame.line_vertices.get_handle());

    ogfx::BufferWriteInfo write{};

    write.data = vertices.data();
    write.size = required_size;
    write.offset = 0;

    buffer->write(write);

    m_line_vertex_count = static_cast<uint32_t>(vertices.size());

    frame.vertex_read->set_active(true);
}

void SelectionHighlightFeature::draw_lines(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                           orendergraph::RasterContext& context)
{
    if (m_line_vertex_count < 2 || m_viewport_width == 0 || m_viewport_height == 0)
    {
        return;
    }

    const uint32_t frame_index = m_desc.graphics.current_frame();

    const FrameResources& frame = m_frames[frame_index];

    // Camera constants.

    HighlightConstants constants{};

    constants.view_projection = m_desc.view().view_projection;

    constants.viewport_params = {static_cast<float>(m_viewport_width), static_cast<float>(m_viewport_height),
                                 m_line_thickness, 1.0f};

    ogfx::InlineConstantsInfo constants_info{};

    constants_info.layout = context.pipeline_layout;

    constants_info.stages = ogfx::ShaderStageFlags::Vertex | ogfx::ShaderStageFlags::Fragment;

    constants_info.offset = 0;
    constants_info.size = sizeof(HighlightConstants);
    constants_info.data = &constants;

    // Bind the shared line vertex buffer.

    ogfx::VertexBufferBindInfo vertex_bind{};

    vertex_bind.buffer = rg.get_resource(frame.line_vertices.get_handle());

    vertex_bind.binding = 0;
    vertex_bind.offset = 0;

    cmd.bind_vertex_buffer(vertex_bind);

    // Draw parameters shared by every pipeline

    ogfx::DrawInfo draw{};

    draw.vertex_count = 6;
    draw.instance_count = m_line_vertex_count / 2;
    draw.first_vertex = 0;
    draw.first_instance = 0;

    // Render the line batch with a given depth mode
    // and opacity multiplier

    const auto draw_batch = [&](ogfx::GraphicsPipeline* pipeline, float opacity, bool dashed)
    {
        if (!pipeline || opacity <= 0.0f)
            return;

        ogfx::PipelineBindInfo bind{};
        bind.pipeline = pipeline;

        cmd.bind_pipeline(bind);

        constants.viewport_params.w = opacity;

        constants.dash_params = {m_dash_length, m_gap_length, dashed ? 1.0f : 0.0f, 0.0f};

        cmd.set_inline_constants(constants_info);

        cmd.draw(draw);
    };

    switch (m_depth_mode)
    {
    case HighlightDepthMode::Visible:
    {
        draw_batch(context.pipeline, 1.0f, false);

        break;
    }

    case HighlightDepthMode::XRay:
    {
        draw_batch(m_occluded_line_pipeline, m_occluded_opacity, m_occluded_dashed);

        draw_batch(context.pipeline, 1.0f, false);

        break;
    }

    case HighlightDepthMode::Always:
    {
        draw_batch(m_always_line_pipeline, 1.0f, false);

        break;
    }
    }
}

void SelectionHighlightFeature::draw_mask_mesh(ogfx::CommandBuffer& cmd, const PreparedMesh& prepared)
{
    const auto& mesh = prepared.mesh;

    const uint32_t position_binding = prepared.vertex_input.bindings.front().binding;

    const auto vertex =
        std::find_if(mesh.vertex_bindings.begin(), mesh.vertex_bindings.end(),
                     [position_binding](const auto& binding) { return binding.binding == position_binding; });

    if (vertex == mesh.vertex_bindings.end() || !vertex->buffer)
    {
        return;
    }

    ogfx::VertexBufferBindInfo vertex_bind{};

    vertex_bind.buffer = vertex->buffer;
    vertex_bind.binding = vertex->binding;
    vertex_bind.offset = vertex->offset;

    cmd.bind_vertex_buffer(vertex_bind);

    if (mesh.is_indexed())
    {
        ogfx::IndexBufferBindInfo index_bind{};

        index_bind.buffer = mesh.index_buffer;
        index_bind.offset = mesh.index_offset;
        index_bind.index_type = mesh.index_type;

        cmd.bind_index_buffer(index_bind);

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

ogfx::GraphicsPipeline* SelectionHighlightFeature::get_mask_pipeline(orendergraph::RenderGraph& rg,
                                                                     const ogfx::VertexInputStateDesc& vertex_input,
                                                                     MaskPass pass)
{
    auto& context = m_mask_node->context();

    const auto& desc = m_mask_node->descriptor();

    // Reuse the default visible mask pipeline

    if (pass == MaskPass::Visible && omega::same_layout(desc.vertex_input, vertex_input))
    {
        return context.pipeline;
    }

    // Find an existing variant

    for (const MaskPipeline& variant : m_mask_pipelines)
    {
        if (variant.pass == pass && omega::same_layout(variant.vertex_input, vertex_input))
        {
            return variant.pipeline;
        }
    }

    // Create a pipeline variant

    auto pipeline_desc = context.describe_pipeline(desc);

    pipeline_desc.vertex_input = vertex_input;

    if (pass == MaskPass::Complete)
    {
        // Render the complete projected geometry,
        // ignoring scene occlusion

        pipeline_desc.depth_stencil.depth_test_enable = false;

        pipeline_desc.depth_stencil.depth_write_enable = false;

        pipeline_desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Always;

        // Only modify the green channel

        pipeline_desc.color_blend.attachments[0].write_mask = ogfx::ColorComponent::Green;
    }

    auto* pipeline = rg.get_or_create_object<ogfx::GraphicsPipeline>(pipeline_desc);

    m_mask_pipelines.push_back({.vertex_input = vertex_input, .pass = pass, .pipeline = pipeline});

    return pipeline;
}

void SelectionHighlightFeature::release_mask_pipelines(orendergraph::RenderGraph& rg)
{
    for (const MaskPipeline& variant : m_mask_pipelines)
    {
        rg.release_object(variant.pipeline);
    }

    m_mask_pipelines.clear();
}

void SelectionHighlightFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    release_mask_pipelines(rg);
    release_line_pipeline_variants(rg);

    // Recreate the selection mask

    create_mask_resources(rg);

    // Update mask framebuffer and pipeline

    {
        auto& context = m_mask_node->context();

        auto& desc = m_mask_node->descriptor();

        describe_framebuffer(rg, desc, m_selection_mask, m_selection_mask_view);

        context.create_framebuffers(rg, desc);

        context.create_pipeline(rg, desc);
    }

    // Update outline compute descriptors

    {
        auto& context = m_outline_node->context();

        auto& desc = m_outline_node->descriptor();

        desc.resource_writes_desc[0] = outline_resource_write();

        context.update_resource_set(rg, desc.resource_writes_desc[0]);

        update_outline_dispatch(rg, desc);
    }

    // Update line framebuffer and pipeline

    {
        auto& context = m_line_node->context();

        auto& desc = m_line_node->descriptor();

        describe_framebuffer(rg, desc, m_desc.color_image, m_desc.color_image_view);

        context.create_framebuffers(rg, desc);

        context.create_pipeline(rg, desc);
    }

    create_line_pipeline_variants(rg);
}

void SelectionHighlightFeature::set_viewport_size(uint32_t width, uint32_t height)
{
    m_viewport_width = width;
    m_viewport_height = height;

}

void SelectionHighlightFeature::prepare(omega::AssetUsageContext& usage)
{
    m_prepared_meshes.clear();

    if (m_viewport_width == 0 || m_viewport_height == 0)
    {
        return;
    }

    auto& assets = m_desc.graphics.assets();

    const omega::AssetRequest request{.priority = omega::AssetPriority::Interactive, .allow_fallback = false};

    for (const MeshHighlight& highlight : m_desc.draw_list.mesh_highlights())
    {
        const auto* metadata = assets.metadata(highlight.mesh);

        if (!metadata)
            continue;

        auto vertex_input = omega::position_vertex_layout(metadata->vertex_input);

        if (!vertex_input)
            continue;

        const auto mesh = assets.acquire(highlight.mesh, usage, request);

        if (!mesh || !mesh.view->is_valid())
            continue;

        if (m_prepared_meshes.empty())
        {
            m_outline_color = highlight.color;
        }

        m_prepared_meshes.push_back({.mesh = *mesh.view, .model = highlight.model, .vertex_input = std::move(*vertex_input)});
    }
}

void SelectionHighlightFeature::create_mask_resources(orendergraph::RenderGraph& rg)
{
    const ogfx::Image* color = rg.get_resource(m_desc.color_image);

    ogfx::ImageDesc image_desc{};
    image_desc.width = color->width();
    image_desc.height = color->height();
    image_desc.format = ogfx::Format::RG8_UNORM;
    image_desc.usage = ogfx::ImageUsage::ColorAttachment | ogfx::ImageUsage::Sampled;

    if (!m_selection_mask.is_valid())
    {
        m_selection_mask = rg.create_resource<ogfx::Image>(image_desc);
    }
    else if (!rg.replace_resource<ogfx::Image>(m_selection_mask, image_desc))
    {
        throw std::runtime_error("Failed to recreate selection mask");
    }
    else
    {
        rg.reset_resource_state(m_selection_mask);
    }

    ogfx::ImageViewDesc view_desc{};

    view_desc.image = rg.get_resource(m_selection_mask);

    view_desc.aspect = ogfx::ImageAspect::Color;

    if (!m_selection_mask_view.is_valid())
    {
        m_selection_mask_view = rg.create_resource<ogfx::ImageView>(view_desc);
    }
    else if (!rg.replace_resource<ogfx::ImageView>(m_selection_mask_view, view_desc))
    {
        throw std::runtime_error("Failed to recreate selection mask view");
    }
    else
    {
        rg.reset_resource_state(m_selection_mask_view);
    }
}

void SelectionHighlightFeature::describe_mask_pipeline(orendergraph::RasterContext::Desc& desc)
{
    const std::filesystem::path shader_dir = "shaders/";

    desc.vertex_shader_desc.stage = ogfx::ShaderStage::Vertex;

    desc.vertex_shader_desc.entry_point = "VSMain";

    desc.vertex_shader_desc.bytecode = load_shader(shader_dir / ("highlight/selection_mask.vert." OGRAPHICS_SHADER_FORMAT));

    desc.fragment_shader_desc.stage = ogfx::ShaderStage::Fragment;

    desc.fragment_shader_desc.entry_point = "PSMain";

    desc.fragment_shader_desc.bytecode =
        load_shader(shader_dir / ("highlight/selection_mask.frag." OGRAPHICS_SHADER_FORMAT));

    // Mesh vertex input

    desc.vertex_input = omega::position_vertex_layout(omega::standard_vertex_layout()).value();

    // Inline constants

    ogfx::InlineConstantRange constants_range{};

    constants_range.stages = ogfx::ShaderStageFlags::Vertex;

    constants_range.offset = 0;

    constants_range.size = sizeof(SelectionMaskConstants);

    desc.inline_constants_ranges = {constants_range};

    // Input assembly

    desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;

    desc.input_assembly.primitive_restart_enable = false;

    // Rasterization settings

    desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;

    desc.rasterization.cull_mode = ogfx::CullMode::Back;

    desc.rasterization.front_face = ogfx::FrontFace::CounterClockwise;

    desc.multisampling.rasterization_samples = ogfx::SampleCount::Count1;

    // Preserve the scene depth

    desc.depth_stencil.depth_test_enable = true;
    desc.depth_stencil.depth_write_enable = false;

    desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Equal;

    desc.depth_stencil.stencil_test_enable = false;

    // Binary mask: no blending

    ogfx::ColorBlendAttachmentDesc blend{};

    blend.blend_enable = false;

    blend.write_mask = ogfx::ColorComponent::Red;

    desc.color_blend.attachments = {blend};
}

void SelectionHighlightFeature::add_mask_node(orendergraph::RenderGraph& rg)
{
    m_mask_node = rg.add_node<orendergraph::RasterContext>(
        "Selection Mask",

        [this](orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
        {
            // Write the selection mask

            rg.write(m_selection_mask, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color},
                     ogfx::ImageState::RenderTarget, true);

            // Reuse the original scene depth

            rg.read(m_desc.depth_image, ogfx::ImageState::DepthStencil, {ogfx::ImageAspect::Depth});

            // Mask attachment

            ogfx::RenderPassAttachmentDesc mask{};
            mask.format = ogfx::Format::RG8_UNORM;
            mask.load_op = ogfx::LoadOp::Clear;
            mask.store_op = ogfx::StoreOp::Store;
            mask.initial_state = ogfx::ImageState::RenderTarget;
            mask.final_state = ogfx::ImageState::RenderTarget;
            mask.image_aspect = ogfx::ImageAspect::Color;

            // Depth attachment

            ogfx::RenderPassAttachmentDesc depth{};

            depth.format = ogfx::Format::D32_FLOAT;

            depth.load_op = ogfx::LoadOp::Load;

            depth.store_op = ogfx::StoreOp::Store;

            depth.initial_state = ogfx::ImageState::DepthStencil;

            depth.final_state = ogfx::ImageState::DepthStencil;

            depth.image_aspect = ogfx::ImageAspect::Depth;

            desc.render_pass_desc.attachments = {mask, depth};

            // Clear the mask, but not the scene depth

            ogfx::ClearValue clear{};

            clear.type = ogfx::ClearValueType::Color;

            clear.color = {0.0f, 0.0f, 0.0f, 0.0f};

            desc.clear_values = {clear};

            describe_framebuffer(rg, desc, m_selection_mask, m_selection_mask_view);

            describe_mask_pipeline(desc);
        });

    m_mask_node->set_execute([this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                    orendergraph::RenderGraphNode<orendergraph::RasterContext>& node)
                             { draw_mask(rg, cmd, node.context()); });
}

void SelectionHighlightFeature::draw_mask(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                          orendergraph::RasterContext& context)
{
    if (m_prepared_meshes.empty())
        return;

    SelectionMaskConstants constants{};

    constants.view_projection = m_desc.view().view_projection;

    ogfx::InlineConstantsInfo push{};

    push.layout = context.pipeline_layout;
    push.stages = ogfx::ShaderStageFlags::Vertex;
    push.offset = 0;
    push.size = sizeof(SelectionMaskConstants);
    push.data = &constants;

    // The raster execution policy has already
    // bound the default visible pipeline.

    const ogfx::GraphicsPipeline* bound_pipeline = context.pipeline;

    const auto draw_pass = [&](MaskPass pass)
    {
        for (const PreparedMesh& prepared : m_prepared_meshes)
        {
            auto* pipeline = get_mask_pipeline(rg, prepared.vertex_input, pass);

            if (pipeline != bound_pipeline)
            {
                ogfx::PipelineBindInfo bind{};
                bind.pipeline = pipeline;

                cmd.bind_pipeline(bind);

                bound_pipeline = pipeline;
            }

            constants.model = prepared.model;

            cmd.set_inline_constants(push);

            draw_mask_mesh(cmd, prepared);
        }
    };

    switch (m_depth_mode)
    {
    case HighlightDepthMode::Visible:
    {
        draw_pass(MaskPass::Visible);
        break;
    }

    case HighlightDepthMode::XRay:
    {
        draw_pass(MaskPass::Complete);
        draw_pass(MaskPass::Visible);
        break;
    }

    case HighlightDepthMode::Always:
    {
        draw_pass(MaskPass::Complete);
        break;
    }
    }
}

orendergraph::ResourceWriteDesc SelectionHighlightFeature::outline_resource_write() const
{
    orendergraph::ImageBinding mask_binding{};

    mask_binding.binding = 0;

    mask_binding.image_view = m_selection_mask_view;

    mask_binding.image_state = ogfx::ImageState::ShaderRead;

    orendergraph::ImageBinding color_binding{};

    color_binding.binding = 1;

    color_binding.image_view = m_desc.color_image_view;

    color_binding.image_state = ogfx::ImageState::Common;

    orendergraph::ResourceWriteDesc write{};

    write.resource_set_idx = 0;

    write.write_info.textures = {mask_binding, color_binding};

    return write;
}

void SelectionHighlightFeature::update_outline_dispatch(orendergraph::RenderGraph& rg,
                                                        orendergraph::ComputeContext::Desc& desc)
{
    const ogfx::Image* image = rg.get_resource(m_desc.color_image);

    desc.group_count_x = (image->width() + outline_workgroup_size - 1) / outline_workgroup_size;
    desc.group_count_y = (image->height() + outline_workgroup_size - 1) / outline_workgroup_size;
    desc.group_count_z = 1;
}

void SelectionHighlightFeature::add_outline_node(orendergraph::RenderGraph& rg)
{
    m_outline_node = rg.add_node<orendergraph::ComputeContext>(
        "Selection Outline",

        [this](orendergraph::RenderGraph& rg, orendergraph::ComputeContext::Desc& desc)
        {
            // Read the selection mask

            rg.read(m_selection_mask, ogfx::ImageState::ShaderRead, {ogfx::ImageAspect::Color});

            // Read and modify the post-processed color

            rg.write(m_desc.color_image, ogfx::ImageState::Common, {ogfx::ImageAspect::Color});

            // Compute shader

            desc.compute_shader_desc.stage = ogfx::ShaderStage::Compute;

            desc.compute_shader_desc.entry_point = "CSMain";

            desc.compute_shader_desc.bytecode = load_shader(std::filesystem::path("shaders/highlight/") /
                                                            ("selection_outline.comp." OGRAPHICS_SHADER_FORMAT));

            // Resource set layout

            ogfx::ResourceBindingDesc mask_binding{};

            mask_binding.binding = 0;

            mask_binding.type = ogfx::ResourceType::SampledTexture;

            mask_binding.stages = ogfx::ShaderStageFlags::Compute;

            ogfx::ResourceBindingDesc color_binding{};

            color_binding.binding = 1;

            color_binding.type = ogfx::ResourceType::StorageTexture;

            color_binding.stages = ogfx::ShaderStageFlags::Compute;

            ogfx::ResourceSetLayoutDesc layout{};

            layout.bindings = {mask_binding, color_binding};

            desc.resource_set_layouts_desc = {layout};

            // Resource set

            orendergraph::ResourceSetDesc set{};

            set.resource_set_layout_idx = 0;

            desc.resource_sets_desc = {set};

            desc.resource_writes_desc = {outline_resource_write()};

            // Inline constants

            ogfx::InlineConstantRange constants{};

            constants.stages = ogfx::ShaderStageFlags::Compute;

            constants.offset = 0;

            constants.size = sizeof(OutlineConstants);

            desc.inline_constants_ranges = {constants};

            update_outline_dispatch(rg, desc);
        });

    m_outline_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                                       orendergraph::RenderGraphNode<orendergraph::ComputeContext>& node)
                                { compose_outline(cmd, node.context(), node.descriptor()); });
}

void SelectionHighlightFeature::compose_outline(ogfx::CommandBuffer& cmd, orendergraph::ComputeContext& context,
                                                const orendergraph::ComputeContext::Desc& desc)
{
    if (m_prepared_meshes.empty() || m_viewport_width == 0 || m_viewport_height == 0 || m_outline_thickness <= 0.0f)
    {
        return;
    }

    // Outline parameters

    OutlineConstants constants{};
    constants.color = m_outline_color;
    constants.viewport_params = {static_cast<float>(m_viewport_width), static_cast<float>(m_viewport_height),
                                 m_outline_thickness, m_occluded_opacity};
    constants.depth_mode = static_cast<uint32_t>(m_depth_mode);
    constants.dash_params = {m_dash_length, m_gap_length, m_occluded_dashed ? 1.0f : 0.0f, 0.0f};

    ogfx::InlineConstantsInfo push{};

    push.layout = context.pipeline_layout;

    push.stages = ogfx::ShaderStageFlags::Compute;

    push.offset = 0;
    push.size = sizeof(OutlineConstants);
    push.data = &constants;

    cmd.set_inline_constants(push);

    // Bind mask and scene color

    ogfx::ResourceSetBindInfo bind{};
    bind.layout = context.pipeline_layout;
    bind.pipeline_type = ogfx::PipelineType::Compute;
    bind.resource_set = context.resource_sets[0];
    bind.set_index = 0;

    cmd.bind_resource_set(bind);

    cmd.dispatch({desc.group_count_x, desc.group_count_y, desc.group_count_z});
}

void SelectionHighlightFeature::create_line_pipeline_variants(orendergraph::RenderGraph& rg)
{
    auto& context = m_line_node->context();

    const auto& desc = m_line_node->descriptor();

    const auto base = context.describe_pipeline(desc);

    // Occluded fragments only

    {
        auto pipeline_desc = base;

        pipeline_desc.depth_stencil.depth_test_enable = true;
        pipeline_desc.depth_stencil.depth_write_enable = false;

        pipeline_desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Greater;

        m_occluded_line_pipeline = rg.get_or_create_object<ogfx::GraphicsPipeline>(pipeline_desc);
    }

    // Ignore scene depth completely

    {
        auto pipeline_desc = base;

        pipeline_desc.depth_stencil.depth_test_enable = false;
        pipeline_desc.depth_stencil.depth_write_enable = false;

        m_always_line_pipeline = rg.get_or_create_object<ogfx::GraphicsPipeline>(pipeline_desc);
    }
}

void SelectionHighlightFeature::release_line_pipeline_variants(orendergraph::RenderGraph& rg)
{
    if (m_occluded_line_pipeline)
    {
        rg.release_object(m_occluded_line_pipeline);
        m_occluded_line_pipeline = nullptr;
    }

    if (m_always_line_pipeline)
    {
        rg.release_object(m_always_line_pipeline);
        m_always_line_pipeline = nullptr;
    }
}

void SelectionHighlightFeature::set_depth_mode(HighlightDepthMode mode)
{
    m_depth_mode = mode;
}

HighlightDepthMode SelectionHighlightFeature::depth_mode() const
{
    return m_depth_mode;
}

void SelectionHighlightFeature::set_occluded_opacity(float opacity)
{
    m_occluded_opacity = std::clamp(opacity, 0.0f, 1.0f);
}

float SelectionHighlightFeature::occluded_opacity() const
{
    return m_occluded_opacity;
}

void SelectionHighlightFeature::set_occluded_dashed(bool enabled)
{
    m_occluded_dashed = enabled;
}

bool SelectionHighlightFeature::occluded_dashed() const
{
    return m_occluded_dashed;
}

void SelectionHighlightFeature::set_dash_pattern(float dash_length, float gap_length)
{
    m_dash_length = std::clamp(dash_length, 1.0f, 64.0f);
    m_gap_length = std::clamp(gap_length, 0.0f, 64.0f);
}

} // namespace omega_editor