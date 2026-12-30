#ifndef OMEGA_IMPORTING_PREPARED_MODEL_HPP
#define OMEGA_IMPORTING_PREPARED_MODEL_HPP

#include <omega_importing/imported_model.hpp>

#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega_graphics/assets/loading/asset_source.hpp>

#include <string>
#include <vector>

namespace omega::importing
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
    bool casts_shadows = true;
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
    std::vector<std::any> materials;

    std::vector<ModelNode> nodes;
    std::vector<uint32_t> root_nodes;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_PREPARED_MODEL_HPP
