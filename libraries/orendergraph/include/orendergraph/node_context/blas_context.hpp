#ifndef ORENDERGRAPH_CONTEXT_BLAS_HPP
#define ORENDERGRAPH_CONTEXT_BLAS_HPP

#include <orendergraph/resource_descriptors.hpp>

#include <vector>

namespace ogfx
{
class BLAS;
} // namespace ogfx

namespace orendergraph
{

class RenderGraph;

struct BLASContext
{
    struct Desc
    {
        struct GeometryDesc
        {
            std::vector<AccelerationStructureTriangleGeometry> triangle_geometries;
            std::vector<AccelerationStructureAABBGeometry> aabb_geometries;
            ogfx::AccelerationStructureBuildPreference build_preference{};
        };

        std::vector<GeometryDesc> geometries_desc;
    };

    void create(RenderGraph& graph, const Desc& desc);

    void create_blases(RenderGraph& graph, const Desc& desc);
    void release_blases(RenderGraph& graph);

    std::vector<ResourceHandle<ogfx::BLAS>> blas_handles;
    std::vector<ogfx::BLAS*> blases;

  private:
    ResourceHandle<ogfx::BLAS> acquire_blas(RenderGraph& graph, const Desc::GeometryDesc& geometry_desc);
};

} // namespace orendergraph

#endif // ORENDERGRAPH_CONTEXT_BLAS_HPP
