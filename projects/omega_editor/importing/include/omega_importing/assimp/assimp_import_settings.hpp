#ifndef OMEGA_IMPORTING_ASSIMP_IMPORT_SETTINGS_HPP
#define OMEGA_IMPORTING_ASSIMP_IMPORT_SETTINGS_HPP

#include <string>
#include <vector>

namespace omega::importing
{
enum class MaterialWorkflow
{
    MetallicRoughness,
    Phong
};

enum class SpecularTexturePacking
{
    None,
    OcclusionRoughnessMetallic,
    RoughnessMetallicGB
};

struct AssimpImportSettings
{
    MaterialWorkflow workflow = MaterialWorkflow::MetallicRoughness;
    bool flip_uvs = false;
    SpecularTexturePacking specular_packing = SpecularTexturePacking::None;
    bool invert_bc5_green = false;
    bool detect_cutouts = false;
    bool skip_blended_shadows = false;
    bool require_textures = false;
    std::string normal_map_prefix;
    std::vector<std::string> non_casting_materials;
    // Omit geometry using these exact material names while preserving the node hierarchy
    std::vector<std::string> excluded_materials;
};
} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSIMP_IMPORT_SETTINGS_HPP
