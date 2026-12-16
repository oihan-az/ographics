#ifndef OMEGA_PREPARED_MODEL_HPP
#define OMEGA_PREPARED_MODEL_HPP

#include <omega/assets/imported_model.hpp>

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega/graphics/assets/loading/asset_source.hpp>

#include <string>
#include <vector>

namespace omega
{

struct PreparedPrimitive
{
    MeshMetadata metadata;
    AssetSource<MeshAsset> source;

    uint32_t material = invalid_imported_index;
};

struct PreparedMesh
{
    std::string name;

    std::vector<PreparedPrimitive> primitives;
};

struct PreparedTexture
{
    TextureMetadata metadata;
    AssetSource<TextureAsset> source;
};

struct PreparedModel
{
    std::string name;

    std::vector<PreparedMesh> meshes;
    std::vector<PreparedTexture> textures;
    std::vector<ImportedPbrOpaqueMaterial> materials;

    std::vector<ImportedNode> nodes;
    std::vector<uint32_t> root_nodes;
};

} // namespace omega

#endif // OMEGA_PREPARED_MODEL_HPP
