#ifndef OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HPP
#define OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HPP

#include <omega/core/math/vector4.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace omega
{

struct alignas(16) GpuOpaqueMaterial
{
    Vector4 base_color_factor{1.0f};

    uint32_t base_color_texture_index = UINT32_MAX;
    float alpha_cutoff = 0.5f;
    uint32_t alpha_mask = 0;
    uint32_t padding = 0;
};

static_assert(std::is_standard_layout_v<GpuOpaqueMaterial>);
static_assert(std::is_trivially_copyable_v<GpuOpaqueMaterial>);
static_assert(sizeof(GpuOpaqueMaterial) == 32);
static_assert(offsetof(GpuOpaqueMaterial, base_color_factor) == 0);
static_assert(offsetof(GpuOpaqueMaterial, base_color_texture_index) == 16);
static_assert(offsetof(GpuOpaqueMaterial, alpha_cutoff) == 20);
static_assert(offsetof(GpuOpaqueMaterial, alpha_mask) == 24);
static_assert(offsetof(GpuOpaqueMaterial, padding) == 28);

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HPP
