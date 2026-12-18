#ifndef OMEGA_IMPORTED_MODEL_HPP
#define OMEGA_IMPORTED_MODEL_HPP

#include <omega/mesh/mesh_asset.hpp>
#include <omega/texture/texture_asset.hpp>
#include <omega/model/model_node.hpp>

#include <any>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace omega
{

inline constexpr uint32_t invalid_imported_index = std::numeric_limits<uint32_t>::max();

struct ImportedPrimitive
{
    MeshAsset mesh;
    uint32_t material = invalid_imported_index;
};

struct ImportedMesh
{
    std::string name;

    std::vector<ImportedPrimitive> primitives;
};

struct ImportedTexture
{
    TextureAsset texture;
};

struct ImportedModel
{
    std::string name;

    std::vector<ImportedMesh> meshes;
    std::vector<ImportedTexture> textures;
    // Import adapters supply their own material description types
    std::vector<std::any> materials;
    std::vector<ModelNode> nodes;

    std::vector<uint32_t> root_nodes;
};

} // namespace omega

#endif // OMEGA_IMPORTED_MODEL_HPP
