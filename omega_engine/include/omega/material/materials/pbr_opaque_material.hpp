#ifndef OMEGA_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_PBR_OPAQUE_MATERIAL_HPP

#include <omega/core/math/vector3.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/opaque_material.hpp>
#include <omega/texture/texture_handle.hpp>

namespace omega
{

struct PbrOpaqueMaterial
{
    MaterialHandle<OpaqueMaterial> opaque_material{};

    // Metallic-roughness workflow
    float metallic_factor = 1.0f;
    float roughness_factor = 1.0f;

    TextureHandle metallic_roughness_texture{};

    // Normal mapping
    TextureHandle normal_texture{};
    float normal_scale = 1.0f;

    // Ambient occlusion
    TextureHandle occlusion_texture{};
    float occlusion_strength = 1.0f;

    // Emissive
    Vector3 emissive_factor{0.0f};
    TextureHandle emissive_texture{};
};

template <>
struct MaterialTraits<PbrOpaqueMaterial>
{
    static auto textures(const PbrOpaqueMaterial& material)
    {
        return std::array
        {
            material.metallic_roughness_texture,
            material.normal_texture,
            material.occlusion_texture,
            material.emissive_texture
        };
    }

    template <typename TVisitor>
    static void visit_materials(const PbrOpaqueMaterial& material, TVisitor&& visitor)
    {
        visitor(material.opaque_material);
    }
};

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MATERIAL_HPP