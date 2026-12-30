#include <omega_opaque_material_editor/assimp/materials/opaque_material_reader.hpp>
#include <omega_importing/assimp/assimp_texture_reader.hpp>

#include <assimp/GltfMaterial.h>

#include <string_view>

namespace omega::importing
{

ImportedOpaqueMaterial read_assimp_opaque_material(const aiMaterial& source, AssimpTextureReader& textures)
{
    ImportedOpaqueMaterial result;

    aiColor4D base_color{1.0f, 1.0f, 1.0f, 1.0f};
    if (source.Get(AI_MATKEY_BASE_COLOR, base_color) == AI_SUCCESS ||
        source.Get(AI_MATKEY_COLOR_DIFFUSE, base_color) == AI_SUCCESS)
        result.base_color_factor = {base_color.r, base_color.g, base_color.b, base_color.a};

    aiString alpha_mode;
    if (source.Get(AI_MATKEY_GLTF_ALPHAMODE, alpha_mode) == AI_SUCCESS)
        result.alpha_mask = std::string_view(alpha_mode.C_Str()) == "MASK";

    float alpha_cutoff = 0.5f;
    if (source.Get(AI_MATKEY_GLTF_ALPHACUTOFF, alpha_cutoff) == AI_SUCCESS)
        result.alpha_cutoff = alpha_cutoff;

    result.base_color_texture = textures.read(source, aiTextureType_BASE_COLOR, TextureColorSpace::SRGB);
    if (result.base_color_texture == invalid_imported_index)
        result.base_color_texture = textures.read(source, aiTextureType_DIFFUSE, TextureColorSpace::SRGB);

    if (textures.settings().detect_cutouts && alpha_mode.length == 0)
        result.alpha_mask = textures.has_cutout(result.base_color_texture);
    if (!result.alpha_mask)
        result.base_color_factor.w = 1.0f;
    return result;
}

} // namespace omega::importing
