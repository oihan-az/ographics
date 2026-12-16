#ifndef ORENDERGRAPH_CONTEXT_TLAS_HPP
#define ORENDERGRAPH_CONTEXT_TLAS_HPP

#include <orendergraph/resource_descriptors.hpp>

#include <vector>

namespace ogfx
{
class TLAS;
class Buffer;
} // namespace ogfx

namespace orendergraph
{

class RenderGraph;

struct TLASContext
{
    struct Desc
    {
        std::vector<AccelerationStructureInstanceDesc> instances;
        ogfx::AccelerationStructureBuildPreference build_preference{};
    };

    void create(RenderGraph& graph, const Desc& desc);

    void create_instance_buffer(RenderGraph& graph, const Desc& desc);
    void create_tlas(RenderGraph& graph, const Desc& desc);

    void release_instance_buffer(RenderGraph& graph);
    void release_tlas(RenderGraph& graph);

    ResourceHandle<ogfx::TLAS> tlas_handle{};
    ResourceHandle<ogfx::Buffer> instance_buffer_handle{};

    ogfx::TLAS* tlas = nullptr;
    ogfx::Buffer* instance_buffer = nullptr;
};

} // namespace orendergraph

#endif // ORENDERGRAPH_CONTEXT_TLAS_HPP
