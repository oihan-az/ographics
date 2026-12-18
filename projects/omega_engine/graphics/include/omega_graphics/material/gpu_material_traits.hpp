#ifndef OMEGA_GPU_MATERIAL_TRAITS_HPP
#define OMEGA_GPU_MATERIAL_TRAITS_HPP

#include <omega_graphics/material/material_traits.hpp>

#include <cstdint>
#include <optional>
#include <tuple>
#include <utility>

namespace omega
{

template <typename T> struct GpuMaterialTraits
{
    using TextureArray = decltype(MaterialTraits<T>::texture_slots(std::declval<const T&>()));

    static constexpr uint32_t texture_count = static_cast<uint32_t>(std::tuple_size_v<TextureArray>);

    static constexpr std::optional<uint32_t> sampler_binding = std::nullopt;
};

} // namespace omega

#endif // OMEGA_GPU_MATERIAL_TRAITS_HPP
