#include <omega_editor/rendering/static_light_data_feature.hpp>

#include <omega/graphics/resources/light_data_layout.hpp>
#include <omega/graphics/resources/gpu_light_data.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/buffer.hpp>

#include <algorithm>
#include <cassert>
#include <stdexcept>

namespace omega_editor
{

namespace
{

template <typename T>
void create_light_buffer(orendergraph::RenderGraph& rg, omega::DynamicBuffer& buffer,
                         const std::vector<StaticLight<T>>& lights)
{
    using GpuData = omega::GpuComponentData<T>;

    std::vector<GpuData> gpu_lights;
    gpu_lights.reserve(std::max<size_t>(1, lights.size()));

    for (const StaticLight<T>& light : lights)
    {
        gpu_lights.push_back(gpu_component_data(light.light, light.m2w));
    }

    // Ensure the storage buffer descriptor is valid even without lights.
    if (gpu_lights.empty())
        gpu_lights.emplace_back();

    ogfx::BufferDesc desc{};
    desc.size = gpu_lights.size() * sizeof(GpuData);
    desc.usage = ogfx::BufferUsage::Storage;
    desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    if (!buffer.create(rg, desc))
        throw std::runtime_error("Failed to create static light buffer");

    ogfx::BufferWriteInfo write{};
    write.offset = 0;
    write.size = desc.size;
    write.data = gpu_lights.data();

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

StaticLightDataFeature::StaticLightDataFeature(const StaticLightDataFeatureDesc& desc)
    : m_desc(desc), m_resource_set_layout_desc(omega::make_light_data_layout())
{
    m_light_counts.directional_light_count =
        static_cast<uint32_t>(desc.directional_lights.size());

    m_light_counts.point_light_count =
        static_cast<uint32_t>(desc.point_lights.size());

    m_light_counts.spot_light_count =
        static_cast<uint32_t>(desc.spot_lights.size());
}

void StaticLightDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    create_resources(rg);
    add_node(rg);
}

void StaticLightDataFeature::create_resources(orendergraph::RenderGraph& rg)
{
    create_light_buffer(rg, m_directional_lights, m_desc.directional_lights);
    create_light_buffer(rg, m_point_lights, m_desc.point_lights);
    create_light_buffer(rg, m_spot_lights, m_desc.spot_lights);
}

void StaticLightDataFeature::describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc)
{
    desc.resource_set_layouts_desc.push_back(m_resource_set_layout_desc);

    orendergraph::ResourceSetDesc set{};
    set.resource_set_layout_idx = 0;

    desc.resource_sets_desc.push_back(set);

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = 0;

    write.write_info.buffers =
    {
        buffer_binding(0, m_directional_lights),
        buffer_binding(1, m_point_lights),
        buffer_binding(2, m_spot_lights)
    };

    desc.resource_writes_desc.push_back(write);
}

void StaticLightDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>
    (
        "Static Light Data",
        [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        {
            describe_resource_sets(desc);
        }
    );
}

ogfx::ResourceSet* StaticLightDataFeature::resource_set(uint32_t) const
{
    assert(m_node);

    return m_node->context().resource_sets[0];
}

omega::GpuLightCounts StaticLightDataFeature::light_counts(uint32_t) const
{
    return m_light_counts;
}

} // namespace omega_editor