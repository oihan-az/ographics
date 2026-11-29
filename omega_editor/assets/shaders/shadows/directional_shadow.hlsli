#ifndef OMEGA_DIRECTIONAL_SHADOW_HLSLI
#define OMEGA_DIRECTIONAL_SHADOW_HLSLI

#include "shadow_map_2D.hlsli"
#include "shadow_filter.hlsli"

struct DirectionalShadow
{
    // x = first cascade record
    // y = number of cascades
    // z/w = reserved
    uint4 cascade_range;

    // x = depth bias
    // y = normal bias
    // z/w = reserved
    float4 parameters;

    // Shared filtering parameters
    ShadowFilter filter;
};

struct DirectionalCascade
{
    float4x4 view_projection;

    // x = logical near distance
    // y = logical far distance
    // z = extended rendering far distance
    // w = shadow map resolution
    float4 distances;

    // x = projection near plane
    // y = projection far plane
    // z = light-space to UV projection scale
    // w = reserved
    float4 projection_parameters;

    // x = shadow texture descriptor index
    // y/z/w = reserved
    uint4 resource_indices;
};

float sample_directional_shadow(
    Texture2D<float> shadow_map,
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    DirectionalShadow shadow,
    DirectionalCascade cascade,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    ShadowFilter filter = shadow.filter;
    filter.parameters.w = cascade.projection_parameters.z;

    return sample_shadow_2d(
        shadow_map,
        shadow_sampler,
        shadow_depth_sampler,
        cascade.view_projection,
        world_position,
        normal,
        shadow.parameters.x,
        shadow.parameters.y,
        cascade.projection_parameters.x,
        cascade.projection_parameters.y,
        false,
        cascade.distances.w,
        filter,
        screen_position
    );
}

#endif // OMEGA_DIRECTIONAL_SHADOW_HLSLI