#ifndef ORENDERGRAPH_CONTEXT_RESOURCE_SET_HPP
#define ORENDERGRAPH_CONTEXT_RESOURCE_SET_HPP

#include <orendergraph/resource_descriptors.hpp>

#include <ogfx/resource_set_layout.hpp>

#include <cstdint>
#include <vector>

namespace ogfx
{

class ResourceSet;

} // namespace ogfx

namespace orendergraph
{

class RenderGraph;

struct ResourceSetContext
{
    struct Desc
    {
        std::vector<ogfx::ResourceSetLayoutDesc> resource_set_layouts_desc;
        std::vector<ResourceSetDesc> resource_sets_desc;
        std::vector<ResourceWriteDesc> resource_writes_desc;
    };

    void create(RenderGraph& graph, const Desc& desc);
    void release(RenderGraph& graph);

    void create_resource_set_layouts(RenderGraph& graph, const Desc& desc);
    void create_resource_sets(RenderGraph& graph, const Desc& desc);

    void release_resource_set_layouts(RenderGraph& graph);
    void release_resource_sets(RenderGraph& graph);

    void replace_resource_set(RenderGraph& graph, const ResourceSetDesc& desc, uint32_t resource_set_index);

    void update_resource_set(RenderGraph& graph, const ResourceWriteDesc& desc);

    std::vector<const ogfx::ResourceSetLayout*> resource_set_layouts;
    std::vector<ogfx::ResourceSet*> resource_sets;
};

} // namespace orendergraph

#endif // ORENDERGRAPH_CONTEXT_RESOURCE_SET_HPP
