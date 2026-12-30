#ifndef OMEGA_IMPORTING_IMPORTED_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_IMPORTING_IMPORTED_PBR_OPAQUE_MATERIAL_HPP

#include <omega_opaque_material_editor/model/materials/imported_opaque_material.hpp>
#include <omega/core/math/vector3.hpp>

namespace omega::importing
{

struct ImportedPbrOpaqueMaterial
{
    ImportedOpaqueMaterial opaque_material;
    float metallic_factor = 1.0f;
    float roughness_factor = 1.0f;

    Vector3 emissive_factor{0.0f};
    float normal_scale = 1.0f;
    float occlusion_strength = 1.0f;

    uint32_t metallic_roughness_texture = invalid_imported_index;
    uint32_t normal_texture = invalid_imported_index;
    uint32_t occlusion_texture = invalid_imported_index;
    uint32_t emissive_texture = invalid_imported_index;
    bool double_sided = false;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_IMPORTED_PBR_OPAQUE_MATERIAL_HPP
