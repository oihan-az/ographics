#ifndef OMEGA_GPU_SHADOW_ATLAS_DATA_HPP
#define OMEGA_GPU_SHADOW_ATLAS_DATA_HPP

#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/vector4.hpp>
#include <omega/graphics/resources/gpu_shadow_filter_data.hpp>

#include <array>
#include <cstdint>
#include <limits>

namespace omega
{

struct GpuAtlasShadowLookup
{
    uint32_t data_index = std::numeric_limits<uint32_t>::max();
    uint32_t reserved = std::numeric_limits<uint32_t>::max();
};

struct GpuAtlasShadowHeader
{
    // x = first entry in the shared shadow atlas buffer
    // y = 0 for an unavailable shadow, N for directional, 1 for spot, or 6 for point lights
    std::array<uint32_t, 4> view_range{};

    // x = depth bias
    // y = normal bias
    Vector4 parameters{};

    GpuShadowFilter filter{};
};

template <typename TShadow>
GpuAtlasShadowHeader make_shadow_header(const TShadow& shadow, uint32_t first_view, uint32_t count)
{
    GpuAtlasShadowHeader gpu{};
    gpu.view_range = {first_view, count, 0u, 0u};
    gpu.parameters = Vector4(shadow.compare.depth_bias, shadow.compare.normal_bias, 0.0f, 0.0f);
    gpu.filter.parameters = Vector4(shadow.filter.radius, shadow.filter.light_size, shadow.filter.max_radius, 0.0f);
    gpu.filter.options = {static_cast<uint32_t>(shadow.filter.mode), shadow.filter.blocker_samples,
                          shadow.filter.filter_samples, 0u};
    return gpu;
}

enum class GpuAtlasShadowType : uint32_t
{
    Directional = 0,
    Spot = 1,
    Point = 2
};

struct GpuAtlasShadowView
{
    Matrix4 view_projection{1.0f};

    // xy = normalized tile origin
    // zw = normalized tile size
    Vector4 atlas_uv{};

    // x = logical near
    // y = logical far
    // z = blend far
    // w = tile resolution
    Vector4 distances{};

    // x = near
    // y = far
    // z = light space to local UV scale
    Vector4 projection_parameters{};

    // x = atlas descriptor index
    // y = light type
    // z = view index
    std::array<uint32_t, 4> indices{std::numeric_limits<uint32_t>::max(), 0, 0, 0};
};

} // namespace omega

#endif // OMEGA_GPU_SHADOW_ATLAS_DATA_HPP
