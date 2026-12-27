#ifndef OMEGA_DENSITY_HLSLI
#define OMEGA_DENSITY_HLSLI

float exponential_height_density(float world_height, float base_height, float height_falloff)
{
    const float height = max(world_height - base_height, 0.0f);
    return exp(-height * height_falloff);
}

#endif // OMEGA_DENSITY_HLSLI
