#ifndef ORENDERER_RENDER_PIPELINE_TIMINGS_HPP
#define ORENDERER_RENDER_PIPELINE_TIMINGS_HPP

#include <orendergraph/render_graph_timings.hpp>

#include <cstdint>
#include <vector>

namespace orenderer
{

struct RenderFeatureTimings
{
    uint32_t feature_index = 0;
    std::string name;

    double gpu_time_ms = 0.0;

    std::vector<uint32_t> node_indices;
};

struct RenderPipelineTimings
{
    uint64_t frame_index = 0;

    double gpu_time_ms = 0.0;

    orendergraph::RenderGraphTimings graph;

    std::vector<RenderFeatureTimings> features;
};

} // namespace orenderer

#endif // ORENDERER_RENDER_PIPELINE_TIMINGS_HPP
