#ifndef OMEGA_SHADOW_CASCADE_HLSLI
#define OMEGA_SHADOW_CASCADE_HLSLI

#include "directional_shadow.hlsli"

float sample_shadow_cascades(
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    AtlasShadowHeader shadow,
    StructuredBuffer<AtlasShadowView> views,
    float camera_depth,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    if (!atlas_shadow_valid(shadow))
        return 1.0f;

    const uint first = shadow.view_range.x;
    const uint count = shadow.view_range.y;

    const AtlasShadowView near_cascade = views[first];
    const AtlasShadowView far_cascade = views[first + count - 1u];

    if (camera_depth < near_cascade.distances.x ||
        camera_depth > far_cascade.distances.y)
    {
        return 1.0f;
    }

    for (uint i = 0u; i < count; ++i)
    {
        const AtlasShadowView cascade = views[first + i];
        const float logical_far = cascade.distances.y;
        const float render_far = cascade.distances.z;

        if (camera_depth > render_far && i + 1u < count)
            continue;

        const float visibility = sample_directional_shadow(
            shadow_atlases, shadow_sampler, shadow_depth_sampler,
            shadow, cascade, world_position, normal, screen_position
        );

        if (i + 1u == count || camera_depth <= logical_far ||
            render_far <= logical_far)
        {
            return visibility;
        }

        const AtlasShadowView next_cascade = views[first + i + 1u];
        const float next_visibility = sample_directional_shadow(
            shadow_atlases, shadow_sampler, shadow_depth_sampler,
            shadow, next_cascade, world_position, normal, screen_position
        );

        const float blend = saturate((camera_depth - logical_far) / (render_far - logical_far));
        return lerp(visibility, next_visibility, blend);
    }

    return 1.0f;
}

#endif // OMEGA_SHADOW_CASCADE_HLSLI
