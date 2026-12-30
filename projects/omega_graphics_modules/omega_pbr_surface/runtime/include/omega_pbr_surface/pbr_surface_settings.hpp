#ifndef OMEGA_PBR_SURFACE_SETTINGS_HPP
#define OMEGA_PBR_SURFACE_SETTINGS_HPP

#include <algorithm>
#include <cmath>

namespace omega
{

struct PbrSurfaceSettings
{
    bool specular_aa = true;
    float normal_variance_scale = 1.0f;
    float mip_variance_scale = 1.0f;
    bool allow_double_sided = false;
};

inline PbrSurfaceSettings validated_pbr_surface(PbrSurfaceSettings s)
{
    const auto scale = [](float v)
    {
        return std::isfinite(v) ? std::clamp(v, 0.f, 4.f) : 1.f;
    };
    s.normal_variance_scale = scale(s.normal_variance_scale);
    s.mip_variance_scale = scale(s.mip_variance_scale);
    return s;
}

} // namespace omega

#endif // OMEGA_PBR_SURFACE_SETTINGS_HPP
