#include <omega/graphics/pipelines/raster_pipeline/features/light_data_feature.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <omega/core/component/component_system.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/transform/transform_system.hpp>

#include <cassert>

namespace omega
{

namespace
{

orendergraph::BufferBinding buffer_binding(uint32_t binding, const DynamicBuffer& buffer)
{
    orendergraph::BufferBinding result{};
    result.binding = binding;
    result.buffer = buffer.get_handle();
    result.offset = 0;
    result.range = buffer.get_capacity();

    return result;
}

orendergraph::ResourceWriteDesc single_buffer_write(uint32_t set_index, const orendergraph::BufferBinding& binding)
{
    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = set_index;
    write.write_info.buffers = {binding};

    return write;
}

} // namespace

LightDataFeature::LightDataFeature(const LightDataFeatureDesc& desc)
    : m_desc(desc), m_directional_light_events(desc.graphics.max_frames_in_flight()),
      m_point_light_events(desc.graphics.max_frames_in_flight()),
      m_spot_light_events(desc.graphics.max_frames_in_flight())
{
    for (uint32_t binding = 0; binding < 3; ++binding)
    {
        ogfx::ResourceBindingDesc desc{};
        desc.binding = binding;
        desc.type = ogfx::ResourceType::StorageBuffer;
        desc.stages = ogfx::ShaderStageFlags::Fragment | ogfx::ShaderStageFlags::Compute;

        m_resource_set_layout_desc.bindings.push_back(desc);
    }
}

void LightDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    create_frame_resources(rg);
    add_node(rg);
}

void LightDataFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    const uint32_t count = m_desc.graphics.max_frames_in_flight();
    m_frame_resources.reserve(count);
    for (uint32_t i = 0; i < count; ++i)
    {
        m_frame_resources.emplace_back(m_desc.components);

        FrameResources& frame = m_frame_resources.back();

        frame.directional_lights.create(rg);
        frame.point_lights.create(rg);
        frame.spot_lights.create(rg);
    }
}

void LightDataFeature::describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc)
{
    desc.resource_set_layouts_desc.push_back(m_resource_set_layout_desc);

    for (uint32_t i = 0; i < m_frame_resources.size(); ++i)
    {
        FrameResources& frame = m_frame_resources[i];

        orendergraph::ResourceSetDesc set{};
        set.resource_set_layout_idx = 0;

        desc.resource_sets_desc.push_back(set);

        const auto directional = buffer_binding(0, frame.directional_lights.get_buffer());
        const auto point = buffer_binding(1, frame.point_lights.get_buffer());
        const auto spot = buffer_binding(2, frame.spot_lights.get_buffer());

        frame.directional_light_write = single_buffer_write(i, directional);
        frame.point_light_write = single_buffer_write(i, point);
        frame.spot_light_write = single_buffer_write(i, spot);

        orendergraph::ResourceWriteDesc initial{};
        initial.resource_set_idx = i;
        initial.write_info.buffers = {directional, point, spot};

        desc.resource_writes_desc.push_back(initial);
    }
}

void LightDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>
    (
        "Light Data", [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        { 
            describe_resource_sets(desc); 
        }
    );

    m_node->set_pre_execute
    (
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd, orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
        { 
            pre_execute(graph, cmd, node); 
        }
    );
}

void LightDataFeature::pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                   orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();
    FrameResources& frame = m_frame_resources[frame_index];

    update_lights(rg, frame);

    m_directional_light_events.clear(frame_index);
    m_point_light_events.clear(frame_index);
    m_spot_light_events.clear(frame_index);

    orendergraph::NodePreExecute<orendergraph::ResourceSetContext>::execute(rg, cmd, node);
}

void LightDataFeature::update_lights(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();

    auto& context = m_node->context();

    auto light_mapper = [this](const auto& light, Entity entity)
    { return gpu_component_data(light, entity, m_desc.transforms); };

    m_directional_light_events.capture(m_desc.events);
    m_point_light_events.capture(m_desc.events);
    m_spot_light_events.capture(m_desc.events);

    auto process_component_buffer = [&](auto& component_buffer, auto& descriptor, const auto& events)
    {
        if (!component_buffer.process_frame(rg, events, light_mapper))
            return;

        const auto& buffer = component_buffer.get_buffer();

        descriptor.write_info.buffers[0].buffer = buffer.get_handle();
        descriptor.write_info.buffers[0].range = buffer.get_capacity();

        context.update_resource_set(rg, descriptor);
    };

    process_component_buffer(frame.directional_lights, frame.directional_light_write, m_directional_light_events.get_events(frame_index));
    process_component_buffer(frame.point_lights, frame.point_light_write, m_point_light_events.get_events(frame_index));
    process_component_buffer(frame.spot_lights, frame.spot_light_write, m_spot_light_events.get_events(frame_index));
}

ogfx::ResourceSet* LightDataFeature::resource_set(uint32_t frame_index) const
{
    assert(m_node);
    assert(frame_index < m_frame_resources.size());

    return m_node->context().resource_sets[frame_index];
}

GpuLightCounts LightDataFeature::light_counts(uint32_t frame_index) const
{
    assert(frame_index < m_frame_resources.size());

    const FrameResources& frame = m_frame_resources[frame_index];

    GpuLightCounts counts{};
    counts.directional_light_count = frame.directional_lights.size();
    counts.point_light_count = frame.point_lights.size();
    counts.spot_light_count = frame.spot_lights.size();

    return counts;
}

} // namespace omega