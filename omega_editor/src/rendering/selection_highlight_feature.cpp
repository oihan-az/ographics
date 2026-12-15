#include <omega_editor/rendering/highlight_draw_list.hpp>
#include <omega_editor/rendering/selection_highlight_feature.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega/loader/loader.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <cstddef>
#include <filesystem>
#include <limits>
#include <stdexcept>

namespace omega_editor
{

namespace
{

constexpr uint32_t initial_vertex_capacity = 1024;

struct HighlightConstants
{
    omega::Matrix4 view_projection{1.0f};

    // XY: displayed viewport dimensions in pixels
    // Z: line thickness in pixels
    // W: reserved
    omega::Vector4 viewport_params{0.0f};
};

static_assert(sizeof(HighlightConstants) == 80);

} // namespace

SelectionHighlightFeature::SelectionHighlightFeature(const SelectionHighlightFeatureDesc& desc) : m_desc(desc) {}

void SelectionHighlightFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    create_frame_resources(rg);

    add_line_node(rg);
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
                                                     orendergraph::RasterContext::Desc& desc)
{
    const ogfx::Image* color = rg.get_resource(m_desc.color_image);

    const ogfx::Image* depth = rg.get_resource(m_desc.depth_image);

    if (color->width() != depth->width() || color->height() != depth->height())
    {
        throw std::runtime_error("Highlight color and depth dimensions do not match");
    }

    const uint32_t width = color->width();
    const uint32_t height = color->height();

    ogfx::FramebufferDesc framebuffer{};

    framebuffer.attachments = {rg.get_resource(m_desc.color_image_view), rg.get_resource(m_desc.depth_image_view)};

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

    // Render area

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

            describe_framebuffer(rg, desc);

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

    // Camera constants

    HighlightConstants constants{};
    constants.view_projection = m_desc.view().view_projection;
    constants.viewport_params = {static_cast<float>(m_viewport_width), static_cast<float>(m_viewport_height),
                                 m_line_thickness, 0.0f};

    ogfx::InlineConstantsInfo constants_info{};

    constants_info.layout = context.pipeline_layout;

    constants_info.stages = ogfx::ShaderStageFlags::Vertex | ogfx::ShaderStageFlags::Fragment;

    constants_info.offset = 0;
    constants_info.size = sizeof(HighlightConstants);
    constants_info.data = &constants;

    cmd.set_inline_constants(constants_info);

    // Vertex buffer

    ogfx::VertexBufferBindInfo vertex_bind{};

    vertex_bind.buffer = rg.get_resource(frame.line_vertices.get_handle());

    vertex_bind.binding = 0;
    vertex_bind.offset = 0;

    cmd.bind_vertex_buffer(vertex_bind);

    // Draw the complete line batch

    ogfx::DrawInfo draw{};

    draw.vertex_count = 6;
    draw.instance_count = m_line_vertex_count / 2;

    draw.first_vertex = 0;
    draw.first_instance = 0;

    cmd.draw(draw);
}

void SelectionHighlightFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    auto& raster_context = m_line_node->context();

    auto& desc = m_line_node->descriptor();

    describe_framebuffer(rg, desc);

    raster_context.create_framebuffers(rg, desc);

    raster_context.create_pipeline(rg, desc);
}

void SelectionHighlightFeature::set_viewport_size(uint32_t width, uint32_t height)
{
    m_viewport_width = width;
    m_viewport_height = height;

}

} // namespace omega_editor