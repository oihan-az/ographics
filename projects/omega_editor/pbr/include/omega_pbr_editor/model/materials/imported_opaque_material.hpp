#ifndef OMEGA_IMPORTING_IMPORTED_OPAQUE_MATERIAL_HPP
#define OMEGA_IMPORTING_IMPORTED_OPAQUE_MATERIAL_HPP

#include <omega_importing/imported_index.hpp>
#include <omega/core/math/vector4.hpp>

namespace omega::importing
{

struct ImportedOpaqueMaterial
{
    Vector4 base_color_factor{1.0f};
    uint32_t base_color_texture = invalid_imported_index;
    bool alpha_mask = false;
    float alpha_cutoff = 0.5f;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_IMPORTED_OPAQUE_MATERIAL_HPP
