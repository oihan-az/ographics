#ifndef OMEGA_DIRECTIONAL_SHADOW_HLSLI
#define OMEGA_DIRECTIONAL_SHADOW_HLSLI

#include "shadows/shadow_map_2D.hlsli"

float sample_directional_shadow(
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    AtlasShadowHeader shadow,
    AtlasShadowView cascade,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    if (cascade.indices.x == INVALID_SHADOW_INDEX)
        return 1.0f;

    // Projection scale
    shadow.filter.parameters.w = cascade.projection_parameters.z;

    return sample_shadow_2d(
        shadow_atlases[NonUniformResourceIndex(cascade.indices.x)],
        shadow_sampler, shadow_depth_sampler,
        shadow, cascade, world_position, normal, false, screen_position);
}

#endif // OMEGA_DIRECTIONAL_SHADOW_HLSLI
