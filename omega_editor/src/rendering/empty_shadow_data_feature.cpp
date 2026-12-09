#include <omega_editor/rendering/empty_shadow_data_feature.hpp>

#include <omega/graphics/resources/shadow_data_layout.hpp>
#include <omega/graphics/resources/shadow_sampler_desc.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/commands/transfer_commands.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/sampler.hpp>

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <vector>

namespace omega_editor
{

namespace
{

template <typename T>
void create_filled_buffer(orendergraph::RenderGraph& rg, omega::DynamicBuffer& buffer, uint32_t count, const T& value,
                          ogfx::BufferUsage usage = ogfx::BufferUsage::Storage)
{
    const std::vector<T> data(std::max(1u, count), value);

    ogfx::BufferDesc desc{};
    desc.size = data.size() * sizeof(T);
    desc.usage = usage;
    desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    if (!buffer.create(rg, desc))
        throw std::runtime_error("Failed to create empty shadow buffer");

    ogfx::BufferWriteInfo write{};
    write.offset = 0;
    write.size = desc.size;
    write.data = data.data();

    rg.get_resource(buffer.get_handle())->write(write);
}

orendergraph::BufferBinding buffer_binding(uint32_t binding, const omega::DynamicBuffer& buffer)
{
    orendergraph::BufferBinding result{};

    result.binding = binding;
    result.buffer = buffer.get_handle();
    result.offset = 0;
    result.range = buffer.get_capacity();

    return result;
}

} // namespace

EmptyShadowDataFeature::EmptyShadowDataFeature(const EmptyShadowDataFeatureDesc& desc)
    : m_desc(desc), m_shadow_data_layout_desc(omega::make_shadow_data_layout()),
      m_atlas_layout_desc(omega::make_shadow_atlas_layout(max_atlas_descriptors()))
{
}

void EmptyShadowDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    create_resources(rg);
    add_node(rg);
}

void EmptyShadowDataFeature::create_resources(orendergraph::RenderGraph& rg)
{
    create_buffers(rg);
    create_fallback(rg);

    m_shadow_sampler = rg.create_resource<ogfx::Sampler>(omega::make_shadow_sampler_desc());

    m_shadow_depth_sampler = rg.create_resource<ogfx::Sampler>(omega::make_shadow_depth_sampler_desc());
}

void EmptyShadowDataFeature::create_buffers(orendergraph::RenderGraph& rg)
{
    create_filled_buffer(rg, m_shadow_headers, 1, omega::GpuAtlasShadowHeader{});
    create_filled_buffer(rg, m_shadow_views, 1, omega::GpuAtlasShadowView{});

    const omega::GpuAtlasShadowLookup lookup{};

    create_filled_buffer(rg, m_directional_lookup, m_desc.light_counts.directional_light_count, lookup);

    create_filled_buffer(rg, m_spot_lookup, m_desc.light_counts.spot_light_count, lookup);

    create_filled_buffer(rg, m_point_lookup, m_desc.light_counts.point_light_count, lookup);
}

void EmptyShadowDataFeature::create_fallback(orendergraph::RenderGraph& rg)
{
    ogfx::ImageDesc image_desc{};
    image_desc.width = 1;
    image_desc.height = 1;
    image_desc.depth = 1;
    image_desc.format = ogfx::Format::D32_FLOAT;
    image_desc.type = ogfx::ImageType::Image2D;
    image_desc.usage = ogfx::ImageUsage::DepthStencil | ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferDst;

    image_desc.mip_levels = 1;
    image_desc.array_layers = 1;

    m_fallback_image = rg.create_resource<ogfx::Image>(image_desc);

    ogfx::ImageViewDesc view_desc{};
    view_desc.image = rg.get_resource(m_fallback_image);
    view_desc.type = ogfx::ImageViewType::View2D;
    view_desc.aspect = ogfx::ImageAspect::Depth;
    view_desc.base_array_layer = 0;
    view_desc.array_layer_count = 1;
    view_desc.base_mip_level = 0;
    view_desc.mip_level_count = 1;

    m_fallback_view = rg.create_resource<ogfx::ImageView>(view_desc);

    create_filled_buffer(rg, m_fallback_staging, 1, 1.0f, ogfx::BufferUsage::TransferSrc);
}

void EmptyShadowDataFeature::initialize_fallback(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    if (m_fallback_initialized)
        return;

    ogfx::ImageTransitionInfo transition{};
    transition.image = rg.get_resource(m_fallback_image);
    transition.aspect = ogfx::ImageAspect::Depth;
    transition.old_state = ogfx::ImageState::Undefined;
    transition.new_state = ogfx::ImageState::TransferDst;
    transition.base_mip_level = 0;
    transition.mip_level_count = 1;
    transition.base_array_layer = 0;
    transition.array_layer_count = 1;

    cmd.transition_image(transition);

    ogfx::BufferToImageCopyInfo copy{};
    copy.buffer = rg.get_resource(m_fallback_staging.get_handle());
    copy.image = rg.get_resource(m_fallback_image);
    copy.buffer_offset = 0;
    copy.aspect = ogfx::ImageAspect::Depth;
    copy.width = 1;
    copy.height = 1;
    copy.depth = 1;
    copy.mip_level = 0;
    copy.base_array_layer = 0;
    copy.array_layer_count = 1;

    cmd.copy_buffer_to_image(copy);

    transition.old_state = ogfx::ImageState::TransferDst;
    transition.new_state = ogfx::ImageState::ShaderRead;

    cmd.transition_image(transition);

    m_fallback_initialized = true;
}

void EmptyShadowDataFeature::describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc)
{
    desc.resource_set_layouts_desc = {m_shadow_data_layout_desc, m_atlas_layout_desc};

    // Shadow metadata
    orendergraph::ResourceSetDesc data_set{};
    data_set.resource_set_layout_idx = 0;

    desc.resource_sets_desc.push_back(data_set);

    orendergraph::ResourceWriteDesc data_write{};
    data_write.resource_set_idx = 0;

    data_write.write_info.buffers = {buffer_binding(0, m_shadow_headers),     buffer_binding(1, m_shadow_headers),
                                     buffer_binding(2, m_shadow_headers),

                                     buffer_binding(3, m_directional_lookup), buffer_binding(4, m_spot_lookup),
                                     buffer_binding(5, m_point_lookup),

                                     buffer_binding(8, m_shadow_views)};

    orendergraph::SamplerBinding comparison_sampler{};
    comparison_sampler.binding = 6;
    comparison_sampler.sampler = m_shadow_sampler;

    orendergraph::SamplerBinding depth_sampler{};
    depth_sampler.binding = 7;
    depth_sampler.sampler = m_shadow_depth_sampler;

    data_write.write_info.samplers = {comparison_sampler, depth_sampler};

    desc.resource_writes_desc.push_back(data_write);

    // Fallback atlas
    orendergraph::ResourceSetDesc atlas_set{};
    atlas_set.resource_set_layout_idx = 1;

    desc.resource_sets_desc.push_back(atlas_set);

    orendergraph::ImageBinding fallback{};
    fallback.binding = 0;
    fallback.array_element = 0;
    fallback.image_view = m_fallback_view;
    fallback.image_state = ogfx::ImageState::ShaderRead;

    orendergraph::ResourceWriteDesc atlas_write{};
    atlas_write.resource_set_idx = 1;
    atlas_write.write_info.textures = {fallback};

    desc.resource_writes_desc.push_back(atlas_write);
}

void EmptyShadowDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>
    (
        "Empty Shadow Data",
        [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        {
            describe_resource_sets(desc);
        }
    );

    m_node->set_pre_execute
    (
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
        {
            initialize_fallback(graph, cmd);

            orendergraph::NodePreExecute<orendergraph::ResourceSetContext>::execute(
                graph, cmd, node);
        }
    );
}

ogfx::ResourceSet* EmptyShadowDataFeature::shadow_data_set(uint32_t) const
{
    assert(m_node);

    return m_node->context().resource_sets[0];
}

ogfx::ResourceSet* EmptyShadowDataFeature::atlas_set(uint32_t) const
{
    assert(m_node);

    return m_node->context().resource_sets[1];
}

} // namespace omega_editor