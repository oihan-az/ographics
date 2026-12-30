#ifndef OMEGA_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_PBR_OPAQUE_MATERIAL_HPP

#include <cstddef>
#include <omega/core/math/vector3.hpp>
#include <omega_graphics/material/material_handle.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_graphics/texture/texture_handle.hpp>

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
    bool double_sided = false;
};

template <> struct MaterialTraits<PbrOpaqueMaterial>
{
    static constexpr MaterialTextureFallback fallback_texture() { return {}; }

    static auto texture_slots(const PbrOpaqueMaterial& material)
    {
        return std::array{MaterialTextureSlot{material.metallic_roughness_texture, fallback_texture()},
                          MaterialTextureSlot{material.normal_texture, {{128, 128, 255, 255}}},
                          MaterialTextureSlot{material.occlusion_texture, fallback_texture()},
                          MaterialTextureSlot{material.emissive_texture, fallback_texture()}};
    }

    static auto textures(const PbrOpaqueMaterial& material)
    {
        const auto slots = texture_slots(material);
        std::array<TextureHandle, std::tuple_size_v<decltype(slots)>> result{};
        for (std::size_t i = 0; i < slots.size(); ++i)
            result[i] = slots[i].texture;
        return result;
    }

    template <typename TVisitor> static void visit_materials(const PbrOpaqueMaterial& material, TVisitor&& visitor)
    {
        visitor(material.opaque_material);
    }
};

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MATERIAL_HPP
