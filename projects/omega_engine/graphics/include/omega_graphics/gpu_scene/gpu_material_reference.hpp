#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_MATERIAL_REFERENCE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_MATERIAL_REFERENCE_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace omega
{

struct alignas(8) GpuMaterialReference
{
    uint32_t base_material_index = UINT32_MAX;
    uint32_t surface_material_index = UINT32_MAX;
};

static_assert(std::is_standard_layout_v<GpuMaterialReference>);
static_assert(std::is_trivially_copyable_v<GpuMaterialReference>);
static_assert(sizeof(GpuMaterialReference) == 8);
static_assert(offsetof(GpuMaterialReference, base_material_index) == 0);
static_assert(offsetof(GpuMaterialReference, surface_material_index) == 4);

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_MATERIAL_REFERENCE_HPP
