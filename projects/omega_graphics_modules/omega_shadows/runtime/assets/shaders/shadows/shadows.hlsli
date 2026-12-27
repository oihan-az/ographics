#ifndef OMEGA_SHADOWS_HLSLI
#define OMEGA_SHADOWS_HLSLI

#include "shadows/shadow_cascade.hlsli"
#include "shadows/spot_shadow.hlsli"
#include "shadows/point_shadow.hlsli"

float evaluate_directional_shadow(
    uint light_index,
    float3 world_position,
    float3 normal,
    float camera_depth,
    StructuredBuffer<ShadowLookup> shadow_lookup,
    StructuredBuffer<AtlasShadowHeader> shadow_data,
    StructuredBuffer<AtlasShadowView> views,
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    float2 screen_position)
{
    const ShadowLookup lookup = shadow_lookup[light_index];
    if (!has_shadow(lookup))
        return 1.0f;

    const AtlasShadowHeader shadow = shadow_data[lookup.data_index];
    return sample_shadow_cascades(
        shadow_atlases, shadow_sampler, shadow_depth_sampler,
        shadow, views, camera_depth, world_position, normal, screen_position
    );
}

float evaluate_spot_shadow(
    uint light_index,
    float3 world_position,
    float3 normal,
    StructuredBuffer<ShadowLookup> shadow_lookup,
    StructuredBuffer<AtlasShadowHeader> shadow_data,
    StructuredBuffer<AtlasShadowView> views,
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    float2 screen_position)
{
    const ShadowLookup lookup = shadow_lookup[light_index];
    if (!has_shadow(lookup))
        return 1.0f;

    const AtlasShadowHeader shadow = shadow_data[lookup.data_index];
    if (!atlas_shadow_valid(shadow) || shadow.view_range.y != 1u)
        return 1.0f;

    const AtlasShadowView view = views[shadow.view_range.x];
    return sample_spot_shadow(
        shadow_atlases, shadow_sampler, shadow_depth_sampler,
        shadow, view, world_position, normal, screen_position);
}

float evaluate_point_shadow(
    uint light_index,
    float3 light_position,
    float light_range,
    float3 world_position,
    float3 normal,
    StructuredBuffer<ShadowLookup> shadow_lookup,
    StructuredBuffer<AtlasShadowHeader> shadow_data,
    StructuredBuffer<AtlasShadowView> views,
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    float2 screen_position)
{
    const ShadowLookup lookup = shadow_lookup[light_index];
    if (!has_shadow(lookup))
        return 1.0f;

    const AtlasShadowHeader shadow = shadow_data[lookup.data_index];
    return sample_point_shadow(
        shadow_atlases, views, shadow_sampler, shadow_depth_sampler,
        shadow, light_position, light_range, world_position, normal,
        screen_position);
}

#endif // OMEGA_SHADOWS_HLSLI
