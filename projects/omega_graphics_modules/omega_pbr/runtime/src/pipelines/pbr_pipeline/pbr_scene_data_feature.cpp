#include <omega_pbr/pipelines/pbr_pipeline/pbr_scene_data_feature.hpp>

#include <omega_pbr/pipelines/pbr_pipeline/pbr_gpu_scene.hpp>
#include <orenderer/render_feature_context.hpp>
#include <ogfx/device.hpp>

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
    }
    catch (...)
    {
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
}

} // namespace omega
