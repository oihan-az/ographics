#include <omega_pbr/pipelines/pbr_pipeline/pbr_scene_data_feature.hpp>

#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>
#include <orenderer/render_feature_context.hpp>
#include <ogfx/device.hpp>

#include <cstddef>
#include <stdexcept>

namespace omega
{

void PbrSceneDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    if (!m_frames.empty())
        throw std::logic_error("PBR scene data already built");

    if (m_frame_count == 0)
        throw std::invalid_argument("PBR scene data requires a frame slot");

    auto& graph = ctx.render_graph();

    const auto limit = graph.device().resource_limits().max_storage_buffer_range;

    ogfx::BufferDesc camera_desc{};
    camera_desc.size = sizeof(GpuCamera);
    camera_desc.usage = ogfx::BufferUsage::Uniform;
    camera_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    using Stage = ogfx::ShaderStageFlags;
    using Type = ogfx::ResourceType;

    ogfx::ResourceSetLayoutDesc layout_desc{};
    layout_desc.bindings = {
        {Camera, Type::UniformBuffer, 1, Stage::Vertex | Stage::Fragment | Stage::Compute},
        {Geometries, Type::StorageBuffer, 1, Stage::Compute},
        {Instances, Type::StorageBuffer, 1, Stage::Vertex | Stage::Compute},
        {References, Type::StorageBuffer, 1, Stage::Fragment},
        {Opaque, Type::StorageBuffer, 1, Stage::Fragment},
        {Pbr, Type::StorageBuffer, 1, Stage::Fragment},
    };

    orendergraph::ResourceSetContext::Desc sets{};
    sets.resource_set_layouts_desc.push_back(layout_desc);
    sets.resource_sets_desc.resize(m_frame_count, orendergraph::ResourceSetDesc{0});

    std::vector<FrameResources> frames(m_frame_count);

    try
    {
        for (auto& frame : frames)
        {
            if (!frame.camera.create(graph, camera_desc) || !frame.geometries.create(graph, limit) ||
                !frame.instances.create(graph, limit) || !frame.references.create(graph, limit) ||
                !frame.opaque.create(graph, limit) || !frame.pbr.create(graph, limit))
            {
                throw std::runtime_error("Failed to create PBR scene buffers");
            }
        }

        m_sets.create(graph, sets);
    }
    catch (...)
    {
        m_sets.release(graph);

        for (auto& frame : frames)
        {
            frame.camera.release(graph);
            frame.geometries.release(graph);
            frame.instances.release(graph);
            frame.references.release(graph);
            frame.opaque.release(graph);
            frame.pbr.release(graph);
        }

        throw;
    }

    m_frames.swap(frames);
    m_graph = &graph;
}

void PbrSceneDataFeature::declare_reads(orendergraph::IRenderGraphNode& geometry,
                                        orendergraph::IRenderGraphNode& lighting,
                                        orendergraph::IRenderGraphNode& shadows) const
{
    if (!m_graph)
        throw std::logic_error("PBR scene data has not been built");

    using Access = ogfx::AccessFlags;
    using Stage = ogfx::PipelineStage;

    for (uint32_t slot = 0; slot < m_frame_count; ++slot)
    {
        const auto& frame = m_frames[slot];
        const auto read = [slot](orendergraph::IRenderGraphNode& node, const auto& buffer, Access access, Stage stage)
        {
            node.read(buffer.get_handle(), {access, stage}).read_frame_slot = slot;
        };

        // Both raster passes resolve the instance and the common alpha-mask data
        for (auto* node : {&geometry, &shadows})
        {
            read(*node, frame.instances, Access::ShaderRead, Stage::VertexShader);
            read(*node, frame.references, Access::ShaderRead, Stage::FragmentShader);
            read(*node, frame.opaque, Access::ShaderRead, Stage::FragmentShader);
        }

        read(geometry, frame.camera, Access::UniformRead, Stage::VertexShader);
        read(geometry, frame.pbr, Access::ShaderRead, Stage::FragmentShader);
        read(lighting, frame.camera, Access::UniformRead, Stage::ComputeShader);
    }
}

void PbrSceneDataFeature::upload(uint32_t slot, const PbrGpuScene& scene, const GpuCamera& camera)
{
    if (!m_graph)
        throw std::logic_error("PBR scene data has not been built");

    auto& resources = m_frames.at(slot);

    ogfx::BufferWriteInfo write{};
    write.data = &camera;
    write.size = sizeof(GpuCamera);
    const auto handle = resources.camera.get_handle();
    m_graph->get_resource(handle)->write(write);
    m_graph->mark_resource_modified(handle);

    resources.geometries.upload(*m_graph, scene.geometries.records());

    resources.instances.upload(*m_graph, scene.instances.records());

    resources.references.upload(*m_graph, scene.references.records());

    resources.opaque.upload(*m_graph, scene.opaque.records());

    resources.pbr.upload(*m_graph, scene.pbr.records());

    update_descriptors(slot);
}

void PbrSceneDataFeature::update_descriptors(uint32_t slot)
{
    auto& frame = m_frames.at(slot);
    auto revisions = frame.bound_revisions;

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = slot;
    auto& buffers = write.write_info.buffers;

    // The camera allocation stays fixed for the lifetime of this slot
    if (revisions[Camera] == 0)
    {
        buffers.push_back({Camera, 0, frame.camera.get_handle(), 0, sizeof(GpuCamera)});
        revisions[Camera] = 1;
    }

    const auto append = [&](Binding binding, const auto& table)
    {
        const auto revision = table.binding_revision();
        if (revisions[binding] == revision)
            return;

        buffers.push_back({binding, 0, table.get_handle(), 0, static_cast<std::size_t>(table.descriptor_range())});
        revisions[binding] = revision;
    };

    append(Geometries, frame.geometries);
    append(Instances, frame.instances);
    append(References, frame.references);
    append(Opaque, frame.opaque);
    append(Pbr, frame.pbr);

    if (buffers.empty())
        return;

    m_sets.update_resource_set(*m_graph, write);
    frame.bound_revisions = revisions;
}

} // namespace omega
