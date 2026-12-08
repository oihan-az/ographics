#ifndef OMEGA_OPAQUE_MATERIAL_HPP
#define OMEGA_OPAQUE_MATERIAL_HPP

#include <omega/core/math/vector4.hpp>
#include <omega/texture/texture_handle.hpp>
#include <omega/material/material_traits.hpp>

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

template <>
struct MaterialTraits<OpaqueMaterial>
{
    static auto textures(const OpaqueMaterial& material)
    {
        return std::array {material.base_color_texture};
    }

    template <typename TVisitor>
    static void visit_materials(const OpaqueMaterial&, TVisitor&&) {}
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_HPP