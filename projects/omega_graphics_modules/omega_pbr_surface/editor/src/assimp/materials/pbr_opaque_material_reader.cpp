#include <omega_pbr_surface_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_opaque_material_editor/assimp/materials/opaque_material_reader.hpp>
#include <omega_importing/assimp/assimp_texture_reader.hpp>

#include <assimp/GltfMaterial.h>

namespace omega::importing
{

ImportedPbrOpaqueMaterial read_assimp_pbr_opaque_material(const aiMaterial& source, AssimpTextureReader& textures)
{
    ImportedPbrOpaqueMaterial result;
    result.opaque_material = read_assimp_opaque_material(source, textures);

    float metallic = 1.0f;
    if (source.Get(AI_MATKEY_METALLIC_FACTOR, metallic) == AI_SUCCESS)
        result.metallic_factor = metallic;

    float roughness = 1.0f;
    if (source.Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness) == AI_SUCCESS)
        result.roughness_factor = roughness;

    aiColor3D emissive{0.0f, 0.0f, 0.0f};
    if (source.Get(AI_MATKEY_COLOR_EMISSIVE, emissive) == AI_SUCCESS)
        result.emissive_factor = {emissive.r, emissive.g, emissive.b};

    result.metallic_roughness_texture = textures.read(source, aiTextureType_METALNESS, TextureColorSpace::Linear);
    result.normal_texture = textures.read(source, aiTextureType_NORMALS, TextureColorSpace::Linear);
    result.occlusion_texture = textures.read(source, aiTextureType_LIGHTMAP, TextureColorSpace::Linear);
    result.emissive_texture = textures.read(source, aiTextureType_EMISSIVE, TextureColorSpace::SRGB);

    return result;
}

} // namespace omega::importing
