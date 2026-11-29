#ifndef OMEGA_SHADOW_CASCADE_HLSLI
#define OMEGA_SHADOW_CASCADE_HLSLI

#include "directional_shadow.hlsli"
#include "shadow_lookup.hlsli"

float sample_shadow_cascade(
    Texture2D<float> shadow_maps[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    DirectionalShadow shadow,
    DirectionalCascade cascade,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    const uint texture_index = cascade.resource_indices.x;
    if (texture_index == INVALID_SHADOW_INDEX)
        return 1.0f;

    return sample_directional_shadow(
        shadow_maps[NonUniformResourceIndex(texture_index)],
        shadow_sampler,
        shadow_depth_sampler,
        shadow,
        cascade,
        world_position,
        normal,
        screen_position
    );
}

float sample_shadow_cascades(
    Texture2D<float> shadow_maps[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    DirectionalShadow shadow,
    StructuredBuffer<DirectionalCascade> cascades,
    float camera_depth,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    const uint first_cascade = shadow.cascade_range.x;
    const uint cascade_count = shadow.cascade_range.y;
    if (cascade_count == 0u || first_cascade == INVALID_SHADOW_INDEX)
        return 1.0f;

    const DirectionalCascade first = cascades[first_cascade];
    const DirectionalCascade last = cascades[first_cascade + cascade_count - 1u];

    // Outside the configured directional shadow range
    if (camera_depth < first.distances.x || camera_depth > last.distances.y)
        return 1.0f;

    // Find the first cascade whose extended coverage
    // contains this fragment
    for (uint i = 0u; i < cascade_count; ++i)
    {
        const DirectionalCascade cascade = cascades[first_cascade + i];

        const float logical_far = cascade.distances.y;
        const float render_far = cascade.distances.z;
        if (camera_depth > render_far && i + 1u < cascade_count)
            continue;

        const float visibility = sample_shadow_cascade(
            shadow_maps,
            shadow_sampler,
            shadow_depth_sampler,
            shadow,
            cascade,
            world_position,
            normal,
            screen_position
        );

        // Last cascade has no successor
        if (i + 1u >= cascade_count)
            return visibility;

        // Before the logical far boundary, use only
        // the currently selected cascade
        if (camera_depth <= logical_far)
            return visibility;

        // No extended overlap for this cascade
        if (render_far <= logical_far)
            return visibility;

        // Inside the extended region
        const DirectionalCascade next_cascade = cascades[first_cascade + i + 1u];

        const float next_visibility = sample_shadow_cascade(
            shadow_maps,
            shadow_sampler,
            shadow_depth_sampler,
            shadow,
            next_cascade,
            world_position,
            normal,
            screen_position
        );

        const float blend = saturate((camera_depth - logical_far) / (render_far - logical_far));
        return lerp(visibility, next_visibility, blend);
    }

    return 1.0f;
}

#endif // OMEGA_SHADOW_CASCADE_HLSLI