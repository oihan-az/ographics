#ifndef OMEGA_MATERIAL_TRAITS_HPP
#define OMEGA_MATERIAL_TRAITS_HPP

#include <omega/texture/texture_handle.hpp>

#include <array>

namespace omega
{

template <typename T>
struct MaterialTraits
{
    static auto textures(const T&)
    {
        return std::array<TextureHandle, 0>{};
    }

    template <typename TVisitor>
    static void visit_materials(const T&, TVisitor&&)
    {
    }
};

} // namespace omega

#endif // OMEGA_MATERIAL_TRAITS_HPP