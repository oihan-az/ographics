#ifndef OMEGA_SCATTERING_HLSLI
#define OMEGA_SCATTERING_HLSLI

#include "medium/phase_function.hlsli"
#include "lights/light_sample.hlsli"

float3 evaluate_volumetric_light(LightSample light, float3 view_direction, float anisotropy)
{
    const float cos_theta = dot(-light.direction, view_direction);
    const float phase = phase_henyey_greenstein(cos_theta, anisotropy);
    return light.radiance * phase;
}

#endif // OMEGA_SCATTERING_HLSLI
