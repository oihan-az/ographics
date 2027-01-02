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

    std::vector<FrameResources> frames(m_frame_count);

    try
    {
        for (auto& frame : frames)
        {
            if (!frame.geometries.create(graph, limit) || !frame.instances.create(graph, limit) ||
                !frame.references.create(graph, limit) || !frame.opaque.create(graph, limit) ||
                !frame.pbr.create(graph, limit))
            {
                throw std::runtime_error("Failed to create PBR scene storage buffers");
            }
        }
    }
    catch (...)
    {
        for (auto& frame : frames)
        {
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

void PbrSceneDataFeature::upload(uint32_t slot, const PbrGpuScene& scene)
{
    if (!m_graph)
        throw std::logic_error("PBR scene data has not been built");

    auto& resources = m_frames.at(slot);

    resources.geometries.upload(*m_graph, scene.geometries.records());

    resources.instances.upload(*m_graph, scene.instances.records());

    resources.references.upload(*m_graph, scene.references.records());

    resources.opaque.upload(*m_graph, scene.opaque.records());

    resources.pbr.upload(*m_graph, scene.pbr.records());
}

} // namespace omega
