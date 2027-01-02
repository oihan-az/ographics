#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_GEOMETRY_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_GEOMETRY_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace omega
{

struct GpuGeometry
{
    uint32_t first_vertex = 0;
    uint32_t vertex_count = 0;
    uint32_t first_index = 0;
    uint32_t index_count = 0;

    constexpr bool is_indexed() const { return index_count != 0; }
};

static_assert(std::is_standard_layout_v<GpuGeometry>);
static_assert(std::is_trivially_copyable_v<GpuGeometry>);
static_assert(sizeof(GpuGeometry) == 16);
static_assert(offsetof(GpuGeometry, first_vertex) == 0);
static_assert(offsetof(GpuGeometry, vertex_count) == 4);
static_assert(offsetof(GpuGeometry, first_index) == 8);
static_assert(offsetof(GpuGeometry, index_count) == 12);

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_GEOMETRY_HPP
