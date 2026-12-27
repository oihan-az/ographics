#ifndef OMEGA_MEDIUM_HLSLI
#define OMEGA_MEDIUM_HLSLI

struct VolumetricMedium
{
    float extinction;
    float3 scattering_albedo;
    float anisotropy;
};

float3 scattering_coefficient(VolumetricMedium medium)
{
    return medium.extinction * medium.scattering_albedo;
}

float3 absorption_coefficient(VolumetricMedium medium)
{
    return medium.extinction * (1.0f - medium.scattering_albedo);
}

#endif // OMEGA_MEDIUM_HLSLI
