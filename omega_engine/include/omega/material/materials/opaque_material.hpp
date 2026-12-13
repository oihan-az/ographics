#ifndef OMEGA_OPAQUE_MATERIAL_HPP
#define OMEGA_OPAQUE_MATERIAL_HPP

#include <cstddef>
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
    static constexpr MaterialTextureFallback fallback_texture() { return {}; }

    static auto texture_slots(const OpaqueMaterial& material)
    {
        return std::array{MaterialTextureSlot{material.base_color_texture,
                                              fallback_texture(), material.alpha_mask}};
    }

    static auto textures(const OpaqueMaterial& material)
    {
        const auto slots = texture_slots(material);
        std::array<TextureHandle, std::tuple_size_v<decltype(slots)>> result{};
        for (std::size_t i = 0; i < slots.size(); ++i) result[i] = slots[i].texture;
        return result;
    }

    template <typename TVisitor>
    static void visit_materials(const OpaqueMaterial&, TVisitor&&) {}
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_HPP