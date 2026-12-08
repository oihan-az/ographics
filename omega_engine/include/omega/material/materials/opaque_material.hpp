#ifndef OMEGA_OPAQUE_MATERIAL_HPP
#define OMEGA_OPAQUE_MATERIAL_HPP

#include <omega/core/math/vector4.hpp>
#include <omega/texture/texture_handle.hpp>

namespace omega
{

struct OpaqueMaterial
{
    // Base color
    Vector4 base_color_factor{1.0f};
    TextureHandle base_color_texture{};

    // Alpha masking
    bool alpha_mask = false;
    float alpha_cutoff = 0.5f;
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_HPP