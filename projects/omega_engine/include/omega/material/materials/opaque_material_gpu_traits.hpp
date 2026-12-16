#ifndef OMEGA_OPAQUE_MATERIAL_GPU_TRAITS_HPP
#define OMEGA_OPAQUE_MATERIAL_GPU_TRAITS_HPP

#include <omega/material/gpu_material_traits.hpp>
#include <omega/material/materials/opaque_material.hpp>

namespace omega
{

template <> struct GpuMaterialTraits<OpaqueMaterial>
{
    static constexpr uint32_t texture_count = 1;
    static constexpr std::optional<uint32_t> sampler_binding = 1;
};

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_GPU_TRAITS_HPP
