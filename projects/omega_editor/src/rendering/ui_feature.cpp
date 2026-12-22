#include <omega_editor/rendering/ui_feature.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/platform/platform_system.hpp>
#include <omega_graphics/graphics_system.hpp>

#include <ogfx/swapchain.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <stdexcept>

namespace omega_editor
{

UIFeature::UIFeature(const UIFeatureDesc& desc) : m_desc(desc) {}

void UIFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& graph = ctx.render_graph();

    ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();

    const uint32_t image_count = swapchain.image_count();

    m_imports_swapchain_images = m_desc.m_swapchain_images.empty();

    // Swapchain images
    if (m_imports_swapchain_images)
    {
        if (m_desc.load_op == ogfx::LoadOp::Load)
        {
            throw std::invalid_argument("Standalone UI rendering requires initialized "
                                        "swapchain contents or a clear load operation");
        }

        m_swapchain_images.resize(image_count);

        for (uint32_t i = 0; i < image_count; ++i)
        {
            m_swapchain_images[i] = graph.import_resource(&swapchain.image(i));
        }
    }
    else
    {
        if (m_desc.m_swapchain_images.size() != image_count)
        {
            throw std::invalid_argument("Invalid UI swapchain image count");
        }

        m_swapchain_images = m_desc.m_swapchain_images;
    }

    // Swapchain image views
    m_swapchain_image_views.resize(image_count);

    for (uint32_t i = 0; i < image_count; ++i)
    {
        m_swapchain_image_views[i] = graph.import_resource(&swapchain.image_view(i));
    }

    add_node(graph);
}

void UIFeature::on_swapchain_recreated(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& graph = ctx.render_graph();

    ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();

    const uint32_t image_count = swapchain.image_count();

    if (image_count != m_swapchain_image_views.size())
    {
        throw std::runtime_error("UI swapchain image count changed");
    }

    // Replace swapchain images only if this feature
    // originally imported them
    if (m_imports_swapchain_images)
    {
        for (uint32_t i = 0; i < image_count; ++i)
        {
            graph.replace_resource(m_swapchain_images[i], &swapchain.image(i));

            graph.reset_resource_state(m_swapchain_images[i]);
        }
    }

    // Replace swapchain image views
    for (uint32_t i = 0; i < image_count; ++i)
    {
        graph.replace_resource(m_swapchain_image_views[i], &swapchain.image_view(i));

        graph.reset_resource_state(m_swapchain_image_views[i]);
    }

    orendergraph::RasterContext& raster_ctx = m_node->context();

    orendergraph::RasterContext::Desc& raster_desc = m_node->descriptor();

    // Recreate framebuffers
    raster_desc.framebuffers_desc.clear();

    for (const auto& image_view : m_swapchain_image_views)
    {
        ogfx::FramebufferDesc framebuffer_desc;

        framebuffer_desc.attachments.push_back(graph.get_resource(image_view));

        framebuffer_desc.width = swapchain.width();
        framebuffer_desc.height = swapchain.height();

        raster_desc.framebuffers_desc.push_back(framebuffer_desc);
    }

    raster_ctx.create_framebuffers(graph, raster_desc);

    // Update rendering dimensions
    raster_desc.width = swapchain.width();
    raster_desc.height = swapchain.height();
}

void UIFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::RasterContext>(
        "UI",

        [this](orendergraph::RenderGraph& rg, orendergraph::RasterContext::Desc& desc)
        {
            ogfx::Swapchain& swapchain = m_desc.graphics.swapchain();

            const auto final_state =
                m_desc.present_after_render ? ogfx::ImageState::Present : ogfx::ImageState::RenderTarget;

            // Dependencies
            m_swapchain_reads.clear();
            m_swapchain_writes.clear();

            for (const auto& image : m_swapchain_images)
            {
                if (m_desc.load_op == ogfx::LoadOp::Load)
                {
                    m_swapchain_reads.push_back(
                        &rg.read(image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}));
                }

                m_swapchain_writes.push_back(
                    &rg.write(image, ogfx::ImageState::RenderTarget, {ogfx::ImageAspect::Color}, final_state, true));
            }

            // Render pass
            ogfx::RenderPassAttachmentDesc attachment;

            attachment.format = swapchain.format();
            attachment.load_op = m_desc.load_op;
            attachment.store_op = ogfx::StoreOp::Store;
            attachment.initial_state = ogfx::ImageState::RenderTarget;

            attachment.final_state = final_state;

            attachment.image_aspect = ogfx::ImageAspect::Color;

            desc.render_pass_desc.attachments = {attachment};

            // Clear values
            if (m_desc.load_op == ogfx::LoadOp::Clear)
            {
                desc.clear_values = {{.type = ogfx::ClearValueType::Color, .color = m_desc.clear_color}};
            }

            // Framebuffers
            for (const auto& image_view : m_swapchain_image_views)
            {
                ogfx::FramebufferDesc framebuffer_desc;

                framebuffer_desc.attachments.push_back(rg.get_resource(image_view));

                framebuffer_desc.width = swapchain.width();
                framebuffer_desc.height = swapchain.height();

                desc.framebuffers_desc.push_back(framebuffer_desc);
            }

            // Runtime rendering settings
            desc.width = swapchain.width();
            desc.height = swapchain.height();
        });

    m_desc.imgui_layer.initialize(m_desc.platform.window(), m_desc.graphics, m_node->descriptor().render_pass_desc);

    m_node->set_prepare(
        [this](orendergraph::RenderGraph&)
        {
            const uint32_t current_image = m_desc.graphics.current_image_index();

            // Only access the acquired swapchain image
            for (uint32_t i = 0; i < m_swapchain_reads.size(); ++i)
            {
                m_swapchain_reads[i]->set_active(i == current_image);
            }

            for (uint32_t i = 0; i < m_swapchain_writes.size(); ++i)
            {
                m_swapchain_writes[i]->set_active(i == current_image);
            }
        });

    m_node->set_pre_execute(
        [this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::RasterContext>& node)
        {
            orendergraph::RasterContext& ctx = node.context();

            orendergraph::RasterContext::Desc& desc = node.descriptor();

            desc.framebuffer_index = m_desc.graphics.current_image_index();

            ogfx::RenderPassBeginInfo render_pass_begin_info;

            render_pass_begin_info.offset_x = desc.offset_x;
            render_pass_begin_info.offset_y = desc.offset_y;

            render_pass_begin_info.width = desc.width;
            render_pass_begin_info.height = desc.height;

            render_pass_begin_info.clear_values = desc.clear_values;

            render_pass_begin_info.render_pass = ctx.render_pass;

            render_pass_begin_info.framebuffer = ctx.framebuffers[desc.framebuffer_index];

            cmd.begin_render_pass(render_pass_begin_info);
        });

    m_node->set_execute([this](orendergraph::RenderGraph&, ogfx::CommandBuffer& cmd,
                               orendergraph::RenderGraphNode<orendergraph::RasterContext>&)
                        { m_desc.imgui_layer.render(cmd); });
}

} // namespace omega_editor
