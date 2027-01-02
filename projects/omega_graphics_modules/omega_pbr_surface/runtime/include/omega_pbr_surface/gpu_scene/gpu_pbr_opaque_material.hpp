#ifndef OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace omega
{

struct alignas(16) GpuPbrOpaqueMaterial
{
    float metallic_factor = 1.0f;
    float roughness_factor = 1.0f;
    float normal_scale = 1.0f;
    float occlusion_strength = 1.0f;

    float emissive_factor[3]{};
    uint32_t double_sided = 0;

    uint32_t metallic_roughness_texture_index = UINT32_MAX;
    uint32_t normal_texture_index = UINT32_MAX;
    uint32_t occlusion_texture_index = UINT32_MAX;
    uint32_t emissive_texture_index = UINT32_MAX;
};

static_assert(std::is_standard_layout_v<GpuPbrOpaqueMaterial>);
static_assert(std::is_trivially_copyable_v<GpuPbrOpaqueMaterial>);
static_assert(sizeof(GpuPbrOpaqueMaterial) == 48);

static_assert(offsetof(GpuPbrOpaqueMaterial, metallic_factor) == 0);
static_assert(offsetof(GpuPbrOpaqueMaterial, roughness_factor) == 4);
static_assert(offsetof(GpuPbrOpaqueMaterial, normal_scale) == 8);
static_assert(offsetof(GpuPbrOpaqueMaterial, occlusion_strength) == 12);
static_assert(offsetof(GpuPbrOpaqueMaterial, emissive_factor) == 16);
static_assert(offsetof(GpuPbrOpaqueMaterial, double_sided) == 28);
static_assert(offsetof(GpuPbrOpaqueMaterial, metallic_roughness_texture_index) == 32);
static_assert(offsetof(GpuPbrOpaqueMaterial, normal_texture_index) == 36);
static_assert(offsetof(GpuPbrOpaqueMaterial, occlusion_texture_index) == 40);
static_assert(offsetof(GpuPbrOpaqueMaterial, emissive_texture_index) == 44);

} // namespace omega

#endif // OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HPP
