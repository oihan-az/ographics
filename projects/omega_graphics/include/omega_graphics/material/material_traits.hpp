#ifndef OMEGA_MATERIAL_TRAITS_HPP
#define OMEGA_MATERIAL_TRAITS_HPP

#include <omega_graphics/texture/texture_handle.hpp>
#include <omega_graphics/texture/texture_view_desc.hpp>

#include <optional>
#include <array>
#include <cstdint>

namespace omega
{

// A type chooses its default fallback and may override individual slots
struct MaterialTextureFallback
{
    std::array<uint8_t, 4> rgba{255, 255, 255, 255};
    TextureHandle texture{}; // optional explicit fallback asset
    bool operator==(const MaterialTextureFallback&) const = default;
};
struct MaterialTextureSlot
{
    TextureHandle texture;
    MaterialTextureFallback fallback;
    bool required_when_assigned = false;
    ogfx::ImageViewType expected_type = ogfx::ImageViewType::View2D;
    std::optional<TextureViewDesc> view;
};

template <typename T> struct MaterialTraits
{
    static constexpr MaterialTextureFallback fallback_texture() { return {}; }
    static auto texture_slots(const T&) { return std::array<MaterialTextureSlot, 0>{}; }
    template <typename TVisitor> static void visit_materials(const T&, TVisitor&&) {}
};

} // namespace omega

#endif // OMEGA_MATERIAL_TRAITS_HPP
