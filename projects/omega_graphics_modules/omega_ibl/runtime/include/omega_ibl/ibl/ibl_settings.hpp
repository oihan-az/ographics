#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{

struct IblSettings
{
    bool enabled = true;
    float diffuse_intensity = 1.0f;
    float specular_intensity = 1.0f;
    int diffuse_samples = 256;
    int specular_samples = 128;
};

inline IblSettings validated_ibl(IblSettings s)
{
    const auto intensity = [](float v)
    {
        return std::isfinite(v) ? std::clamp(v, 0.f, 8.f) : 1.f;
    };
    s.diffuse_intensity = intensity(s.diffuse_intensity);
    s.specular_intensity = intensity(s.specular_intensity);
    s.diffuse_samples = std::clamp(s.diffuse_samples, 1, 1024);
    s.specular_samples = std::clamp(s.specular_samples, 1, 1024);
    return s;
}

} // namespace omega
