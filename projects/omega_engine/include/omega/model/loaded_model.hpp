#ifndef OMEGA_LOADED_MODEL_HPP
#define OMEGA_LOADED_MODEL_HPP

#include <omega/model/model_node.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace omega
{

struct LoadedPrimitive
{
    MeshHandle mesh;
    AssetId material;
};

struct LoadedMesh
{
    std::string name;
    std::vector<LoadedPrimitive> primitives;
};

struct LoadedModel
{
    std::string name;
    std::vector<LoadedMesh> meshes;
    std::vector<ModelNode> nodes;
    std::vector<uint32_t> root_nodes;
    std::vector<AssetId> references;

    size_t primitive_count() const
    {
        size_t count = 0;
        for (const auto& mesh : meshes)
            count += mesh.primitives.size();

        return count;
    }
};

} // namespace omega

#endif // OMEGA_LOADED_MODEL_HPP
