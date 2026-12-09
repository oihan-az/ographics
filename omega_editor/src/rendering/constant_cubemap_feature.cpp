#include <omega_editor/rendering/constant_cubemap_feature.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/transfer_commands.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace omega_editor
{

ConstantCubemapFeature::ConstantCubemapFeature(const ConstantCubemapFeatureDesc& desc) : m_desc(desc) {}

void ConstantCubemapFeature::build(orenderer::RenderFeatureContext& ctx)
{
    auto& rg = ctx.render_graph();

    create_resources(rg);
    add_node(rg);
}

void ConstantCubemapFeature::create_resources(orendergraph::RenderGraph& rg)
{
    ogfx::ImageDesc image_desc{};
    image_desc.type = ogfx::ImageType::Cube;
    image_desc.width = 1;
    image_desc.height = 1;
    image_desc.depth = 1;
    image_desc.format = ogfx::Format::RGBA8_UNORM;
    image_desc.usage = ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferDst;
    image_desc.mip_levels = 1;
    image_desc.array_layers = 6;

    m_image = rg.create_resource<ogfx::Image>(image_desc);

    ogfx::ImageViewDesc view_desc{};
    view_desc.image = rg.get_resource(m_image);
    view_desc.type = ogfx::ImageViewType::Cube;
    view_desc.aspect = ogfx::ImageAspect::Color;
    view_desc.base_mip_level = 0;
    view_desc.mip_level_count = 1;
    view_desc.base_array_layer = 0;
    view_desc.array_layer_count = 6;

    m_image_view = rg.create_resource<ogfx::ImageView>(view_desc);

    // Encode linear color
    const auto encode = [](float value)
    { return static_cast<uint8_t>(std::round(std::clamp(value, 0.0f, 1.0f) * 255.0f)); };

    const std::array<uint8_t, 4> pixel{encode(m_desc.color.x), encode(m_desc.color.y), encode(m_desc.color.z), 255};

    std::array<uint8_t, 24> pixels{};

    for (uint32_t face = 0; face < 6; ++face)
    {
        std::copy(pixel.begin(), pixel.end(), pixels.begin() + face * 4);
    }

    // Staging buffer
    ogfx::BufferDesc staging_desc{};
    staging_desc.size = pixels.size();
    staging_desc.usage = ogfx::BufferUsage::TransferSrc;
    staging_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    if (!m_staging.create(rg, staging_desc))
        throw std::runtime_error("Failed to create constant cubemap staging buffer");

    ogfx::BufferWriteInfo write{};
    write.offset = 0;
    write.size = pixels.size();
    write.data = pixels.data();

    rg.get_resource(m_staging.get_handle())->write(write);
}

void ConstantCubemapFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>
    (
        "Constant Cubemap",
        [this](orendergraph::RenderGraph& graph, orendergraph::ResourceSetContext::Desc&)
        {
            graph.write(
                m_image,
                ogfx::ImageState::TransferDst,
                {ogfx::ImageAspect::Color},
                ogfx::ImageState::TransferDst);
        }
    );

    m_node->set_execute
    (
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>&)
        {
            execute(graph, cmd);
        }
    );
}

void ConstantCubemapFeature::execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    ogfx::BufferToImageCopyInfo copy{};

    copy.buffer = rg.get_resource(m_staging.get_handle());
    copy.image = rg.get_resource(m_image);

    copy.buffer_offset = 0;

    copy.aspect = ogfx::ImageAspect::Color;

    copy.width = 1;
    copy.height = 1;
    copy.depth = 1;

    copy.mip_level = 0;
    copy.base_array_layer = 0;
    copy.array_layer_count = 6;

    cmd.copy_buffer_to_image(copy);
}

} // namespace omega_editor