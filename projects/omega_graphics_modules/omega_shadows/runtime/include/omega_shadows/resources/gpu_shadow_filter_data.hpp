#ifndef OMEGA_GPU_SHADOW_FILTER_DATA_HPP
#define OMEGA_GPU_SHADOW_FILTER_DATA_HPP

#include <omega/core/math/vector4.hpp>

#include <cstdint>
#include <array>

namespace omega
{

struct GpuShadowFilter
{
    // x = PCF radius (texels)
    // y = light size
    // z = maximum PCSS radius (texels)
    // w = light-space to UV projection scale for 2D PCSS
    Vector4 parameters{0.0f};

    // x = ShadowFilterMode
    // y = blocker sample count
    // z = filter sample count
    // w = unused
    std::array<uint32_t, 4> options{};
};

} // namespace omega

#endif // OMEGA_GPU_SHADOW_FILTER_DATA_HPP
