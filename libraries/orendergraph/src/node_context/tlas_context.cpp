
#include <orendergraph/node_context/tlas_context.hpp>

#include <orendergraph/render_graph_core.hpp>

#include <algorithm>
#include <cstring>

namespace orendergraph
{

void TLASContext::create(RenderGraph& graph, const Desc& desc)
{
    create_instance_buffer(graph, desc);
    create_tlas(graph, desc);
}

void TLASContext::create_instance_buffer(RenderGraph& graph, const Desc& desc)
{
    // The existing TLAS references the previous instance buffer.
    release_tlas(graph);
    release_instance_buffer(graph);

    std::vector<ogfx::AccelerationStructureInstance> instances;
    instances.reserve(desc.instances.size());

    for (const AccelerationStructureInstanceDesc& instance_desc : desc.instances)
    {
        ogfx::AccelerationStructureInstance instance{};

        instance.acceleration_structure = graph.get_resource(instance_desc.blas);
        std::memcpy(instance.transform, instance_desc.transform, sizeof(instance.transform));
        instance.custom_index = instance_desc.custom_index;
        instance.mask = instance_desc.mask;
        instance.shader_binding_table_record_offset = instance_desc.shader_binding_table_record_offset;
        instance.flags = instance_desc.flags;

        instances.push_back(instance);
    }

    // Allocate at least one instance's worth of memory so that an
    // empty scene does not require creating a zero-sized buffer
    ogfx::BufferDesc buffer_desc{};
    buffer_desc.size = ogfx::TLAS::instance_size() * std::max<std::size_t>(1, instances.size());
    buffer_desc.usage = ogfx::BufferUsage::AccelerationStructureBuildInput | ogfx::BufferUsage::ShaderDeviceAddress;
    buffer_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    instance_buffer_handle = graph.create_resource<ogfx::Buffer>(buffer_desc);
    instance_buffer = graph.get_resource(instance_buffer_handle);

    if (!instances.empty())
        ogfx::TLAS::write_instances_to_buffer(instances, *instance_buffer);
}

void TLASContext::create_tlas(RenderGraph& graph, const Desc& desc)
{
    release_tlas(graph);

    if (!instance_buffer)
        return;

    ogfx::TLASDesc tlas_desc{};

    tlas_desc.build_preference = desc.build_preference;

    ogfx::AccelerationStructureInstanceGeometry instance_geometry{};

    instance_geometry.instance_count = static_cast<uint32_t>(desc.instances.size());

    instance_geometry.instance_buffer = instance_buffer;
    instance_geometry.instance_offset = 0;

    tlas_desc.instance_geometries.push_back(instance_geometry);

    tlas_handle = graph.create_resource<ogfx::TLAS>(tlas_desc);
    tlas = graph.get_resource(tlas_handle);

    graph.write(tlas_handle);
}

void TLASContext::release_instance_buffer(RenderGraph& graph)
{
    if (instance_buffer)
        graph.release_resource<ogfx::Buffer>(instance_buffer_handle);

    instance_buffer = nullptr;
    instance_buffer_handle = {};
}

void TLASContext::release_tlas(RenderGraph& graph)
{
    if (tlas)
        graph.release_resource<ogfx::TLAS>(tlas_handle);

    tlas = nullptr;
    tlas_handle = {};
}

} // namespace orendergraph