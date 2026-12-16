#include <orendergraph/node_context/pipeline_context.hpp>

#include <orendergraph/render_graph_core.hpp>

#include <ogfx/pipeline_layout.hpp>

namespace orendergraph
{

void PipelineContext::create(RenderGraph& graph, const Desc& desc)
{
    release(graph);

    ResourceSetContext::create(graph, desc);

    create_pipeline_layout(graph, desc);
}

void PipelineContext::release(RenderGraph& graph)
{
    release_pipeline_layout(graph);

    ResourceSetContext::release(graph);
}

void PipelineContext::create_pipeline_layout(RenderGraph& graph, const Desc& desc)
{
    release_pipeline_layout(graph);

    ogfx::PipelineLayoutDesc pipeline_layout_desc{};
    pipeline_layout_desc.set_layouts = resource_set_layouts;
    pipeline_layout_desc.inline_constant_ranges = desc.inline_constants_ranges;

    pipeline_layout = graph.get_or_create_object<ogfx::PipelineLayout>(pipeline_layout_desc);
}

void PipelineContext::release_pipeline_layout(RenderGraph& graph)
{
    if (pipeline_layout)
        graph.release_object(pipeline_layout);

    pipeline_layout = nullptr;
}

} // namespace orendergraph
