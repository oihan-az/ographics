#ifndef OMEGA_IMPORTED_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_IMPORTED_PBR_OPAQUE_MATERIAL_HPP

#include <omega/assets/imported_model.hpp>
#include <omega/core/math/vector3.hpp>
#include <omega/core/math/vector4.hpp>

namespace omega
{

struct ImportedPbrOpaqueMaterial
{
    Vector4 base_color_factor{1.0f};
    float metallic_factor = 1.0f;
    float roughness_factor = 1.0f;

    Vector3 emissive_factor{0.0f};
    float normal_scale = 1.0f;
    float occlusion_strength = 1.0f;

    uint32_t base_color_texture = invalid_imported_index;
    uint32_t metallic_roughness_texture = invalid_imported_index;
    uint32_t normal_texture = invalid_imported_index;
    uint32_t occlusion_texture = invalid_imported_index;
    uint32_t emissive_texture = invalid_imported_index;

    bool alpha_mask = false;
    float alpha_cutoff = 0.5f;
};

} // namespace omega

#endif // OMEGA_IMPORTED_PBR_OPAQUE_MATERIAL_HPP
