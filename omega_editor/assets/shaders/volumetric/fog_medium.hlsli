#ifndef OMEGA_FOG_MEDIUM_HLSLI
#define OMEGA_FOG_MEDIUM_HLSLI

#include "../medium/medium.hlsli"
#include "../medium/density.hlsli"

VolumetricMedium sample_volumetric_medium(float3 world_position, float extinction, float3 scattering_albedo,
                                          float anisotropy, float base_height, float height_falloff)
{
    const float density = exponential_height_density(world_position.y, base_height, height_falloff);

    VolumetricMedium medium;
    medium.extinction = extinction * density;
    medium.scattering_albedo = scattering_albedo;
    medium.anisotropy = anisotropy;
    return medium;
}

#endif // OMEGA_FOG_MEDIUM_HLSLI
