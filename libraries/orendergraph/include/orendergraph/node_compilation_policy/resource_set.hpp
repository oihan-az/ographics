#ifndef ORENDERGRAPH_NODE_COMPILE_RESOURCE_SET_HPP
#define ORENDERGRAPH_NODE_COMPILE_RESOURCE_SET_HPP

#include <orendergraph/node_compilation_policy.hpp>
#include <orendergraph/node_context/resource_set_context.hpp>

namespace orendergraph
{

template <> struct NodeCompile<ResourceSetContext>
{
    static void compile(RenderGraph& graph, ResourceSetContext& context, const ResourceSetContext::Desc& desc)
    {
        context.create(graph, desc);
    }
};

} // namespace orendergraph

#endif // ORENDERGRAPH_NODE_COMPILE_RESOURCE_SET_HPP
