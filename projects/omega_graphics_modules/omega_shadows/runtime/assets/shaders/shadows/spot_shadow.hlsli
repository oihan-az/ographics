#ifndef OMEGA_SPOT_SHADOW_HLSLI
#define OMEGA_SPOT_SHADOW_HLSLI

#include "shadows/shadow_map_2D.hlsli"

float sample_spot_shadow(
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    AtlasShadowHeader shadow,
    AtlasShadowView view,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    if (view.indices.x == INVALID_SHADOW_INDEX)
        return 1.0f;

    // Projection scale
    shadow.filter.parameters.w = view.projection_parameters.z;

    return sample_shadow_2d(
        shadow_atlases[NonUniformResourceIndex(view.indices.x)],
        shadow_sampler, shadow_depth_sampler,
        shadow, view, world_position, normal, true, screen_position);
}

#endif // OMEGA_SPOT_SHADOW_HLSLI
