#ifndef OMEGA_IMPORTING_IMPORTED_MODEL_HPP
#define OMEGA_IMPORTING_IMPORTED_MODEL_HPP

#include <omega_graphics/mesh/mesh_asset.hpp>
#include <omega_importing/imported_texture.hpp>
#include <omega_importing/imported_index.hpp>
#include <omega_importing/model/model_node.hpp>

#include <any>

#include <cstdint>
#include <string>
#include <vector>

namespace omega::importing
{

struct ImportedPrimitive
{
    MeshAsset mesh;
    uint32_t material = invalid_imported_index;
};

struct ImportedMesh
{
    std::string name;

    std::vector<ImportedPrimitive> primitives;
    bool casts_shadows = true;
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

} // namespace omega::importing

#endif // OMEGA_IMPORTING_IMPORTED_MODEL_HPP
