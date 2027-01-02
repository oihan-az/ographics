#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HPP

#include <omega/core/math/matrix4.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace omega
{

struct alignas(16) GpuInstance
{
    Matrix4 model{1.0f};
    uint32_t geometry_index = 0;
    uint32_t material_reference_index = 0;
    uint32_t padding[2]{};
};

static_assert(std::is_standard_layout_v<GpuInstance>);
static_assert(std::is_trivially_copyable_v<GpuInstance>);
static_assert(sizeof(GpuInstance) == 80);
static_assert(offsetof(GpuInstance, model) == 0);
static_assert(offsetof(GpuInstance, geometry_index) == 64);
static_assert(offsetof(GpuInstance, material_reference_index) == 68);
static_assert(offsetof(GpuInstance, padding) == 72);

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HPP
