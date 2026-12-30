#include <omega_pbr_surface_editor/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_opaque_material_editor/assimp/materials/opaque_material_reader.hpp>
#include <omega_importing/assimp/assimp_texture_reader.hpp>

#include <assimp/GltfMaterial.h>
#include <cmath>
#include <algorithm>
#include <string_view>

namespace omega::importing
{

ImportedPbrOpaqueMaterial read_assimp_pbr_opaque_material(const aiMaterial& source, AssimpTextureReader& textures)
{
    ImportedPbrOpaqueMaterial result;
    result.opaque_material = read_assimp_opaque_material(source, textures);

    int two_sided = 0;
    result.double_sided = source.Get(AI_MATKEY_TWOSIDED, two_sided) == AI_SUCCESS && two_sided != 0;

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

    source.Get(AI_MATKEY_GLTF_TEXTURE_SCALE(aiTextureType_NORMALS, 0), result.normal_scale);
    source.Get(AI_MATKEY_GLTF_TEXTURE_STRENGTH(aiTextureType_LIGHTMAP, 0), result.occlusion_strength);

    const auto packing = textures.settings().specular_packing;
    if (packing != SpecularTexturePacking::None)
    {
        const auto packed = textures.read(source, aiTextureType_SPECULAR, TextureColorSpace::Linear);
        result.metallic_roughness_texture = packed;
        // A GB-only map leaves any independent occlusion texture intact
        if (packing == SpecularTexturePacking::OcclusionRoughnessMetallic)
            result.occlusion_texture = packed;
        result.metallic_factor = packed == invalid_imported_index ? 0.0f : 1.0f;
        result.roughness_factor = 1.0f;
    }
    else if (textures.settings().workflow == MaterialWorkflow::Phong)
    {
        // Approximate a Phong lobe with GGX alpha, then convert alpha to perceptual roughness
        result.metallic_factor = 0.0f;
        float exponent = 0.0f;
        if (source.Get(AI_MATKEY_SHININESS, exponent) == AI_SUCCESS)
            result.roughness_factor = std::pow(2.0f / (2.0f + std::max(0.0f, exponent)), 0.25f);

        aiString bump;
        if (source.GetTexture(aiTextureType_HEIGHT, 0, &bump) == AI_SUCCESS &&
            !textures.settings().normal_map_prefix.empty() &&
            std::string_view(bump.C_Str()).find(textures.settings().normal_map_prefix) != std::string_view::npos)
            result.normal_texture = textures.read(source, aiTextureType_HEIGHT, TextureColorSpace::Linear);
    }

    return result;
}

} // namespace omega::importing
