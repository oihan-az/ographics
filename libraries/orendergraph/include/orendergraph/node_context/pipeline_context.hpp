#ifndef ORENDERGRAPH_CONTEXT_PIPELINE_HPP
#define ORENDERGRAPH_CONTEXT_PIPELINE_HPP

#include <orendergraph/node_context/resource_set_context.hpp>

#include <ogfx/inline_constant_range.hpp>

#include <vector>

namespace ogfx
{

class PipelineLayout;

} // namespace ogfx

namespace orendergraph
{

class RenderGraph;

struct PipelineContext : ResourceSetContext
{
    struct Desc : ResourceSetContext::Desc
    {
        std::vector<ogfx::InlineConstantRange> inline_constants_ranges;
    };

    void create(RenderGraph& graph, const Desc& desc);
    void release(RenderGraph& graph);

    void create_pipeline_layout(RenderGraph& graph, const Desc& desc);
    void release_pipeline_layout(RenderGraph& graph);

    ogfx::PipelineLayout* pipeline_layout = nullptr;
};

} // namespace orendergraph

#endif // ORENDERGRAPH_CONTEXT_PIPELINE_HPP
