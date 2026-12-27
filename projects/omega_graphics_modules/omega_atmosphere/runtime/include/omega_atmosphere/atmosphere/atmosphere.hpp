#ifndef OMEGA_ATMOSPHERE_HPP
#define OMEGA_ATMOSPHERE_HPP

#include <omega/core/math/vector3.hpp>

#include <array>
#include <string>

namespace omega
{

struct AtmosphereSettings
{
    bool enabled = true;
    // Empty selects a directional light automatically. Explicit UUIDs never fall back
    std::string sun_id;
    int view_samples = 12;
    int sun_samples = 6;

    // Planet geometry (meters)
    float planet_radius = 6360000.0f;
    float atmosphere_radius = 6460000.0f;

    // Atmospheric density scale heights (meters)
    float rayleigh_scale_height = 8000.0f;
    float mie_scale_height = 1200.0f;

    // Scattering coefficients (1/meters)
    Vector3 rayleigh_scattering{5.8e-6f, 13.5e-6f, 33.1e-6f};
    float mie_scattering = 21.0e-6f;

    // Mie anisotropy, typically between -1 and 1
    float mie_anisotropy = 0.97f;

    // Camera height offset above the surface (meters)
    float ground_offset = 2.0f;

    // Edge length in texels for each of the six environment faces
    static constexpr std::array cubemap_resolutions{64, 128, 256, 512, 1024, 2048};
    int cubemap_resolution = 512;

    static constexpr bool valid_resolution(int value)
    {
        for (int size : cubemap_resolutions)
            if (size == value)
                return true;
        return false;
    }
};

} // namespace omega

#endif // OMEGA_ATMOSPHERE_HPP
