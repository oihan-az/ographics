#ifndef ORENDERGRAPH_RENDER_GRAPH_TIMINGS_HPP
#define ORENDERGRAPH_RENDER_GRAPH_TIMINGS_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace orendergraph
{

struct RenderGraphNodeTiming
{
    uint32_t node_index = 0;
    std::string name;

    double begin_ms = 0.0;
    double end_ms = 0.0;
    double gpu_time_ms = 0.0;

    bool executed = false;
};

struct RenderGraphTimings
{
    uint64_t frame_index = 0;

    double gpu_time_ms = 0.0;

    std::vector<RenderGraphNodeTiming> nodes;
};

} // namespace orendergraph

#endif // ORENDERGRAPH_RENDER_GRAPH_TIMINGS_HPP
