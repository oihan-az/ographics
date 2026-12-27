#ifndef OMEGA_SHADOW_CASCADE_HLSLI
#define OMEGA_SHADOW_CASCADE_HLSLI

#include "shadows/directional_shadow.hlsli"

struct ShadowCascadeSelection
{
    uint primary;
    uint secondary;
    float blend;
};

// Shared by lighting and diagnostic visualization; indices are relative to the shadow range
ShadowCascadeSelection select_shadow_cascade(AtlasShadowHeader shadow, StructuredBuffer<AtlasShadowView> views,
                                             float camera_depth)
{
    ShadowCascadeSelection selection;
    selection.primary = INVALID_SHADOW_INDEX;
    selection.secondary = INVALID_SHADOW_INDEX;
    selection.blend = 0.0f;
    if (!atlas_shadow_valid(shadow))
        return selection;

    const uint first = shadow.view_range.x;
    const uint count = shadow.view_range.y;
    const AtlasShadowView near_cascade = views[first];
    const AtlasShadowView far_cascade = views[first + count - 1u];
    if (camera_depth < near_cascade.distances.x || camera_depth > far_cascade.distances.y)
        return selection;

    for (uint i = 0u; i < count; ++i)
    {
        const AtlasShadowView cascade = views[first + i];
        const float logical_far = cascade.distances.y;
        const float render_far = cascade.distances.z;
        if (camera_depth > render_far && i + 1u < count)
            continue;

        selection.primary = i;
        if (i + 1u == count || camera_depth <= logical_far || render_far <= logical_far)
            return selection;

        selection.secondary = i + 1u;
        selection.blend = saturate((camera_depth - logical_far) / (render_far - logical_far));
        return selection;
    }
    return selection;
}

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
    const ShadowCascadeSelection selection = select_shadow_cascade(shadow, views, camera_depth);
    if (selection.primary == INVALID_SHADOW_INDEX)
        return 1.0f;

    const uint first = shadow.view_range.x;
    const float visibility = sample_directional_shadow(
        shadow_atlases, shadow_sampler, shadow_depth_sampler,
        shadow, views[first + selection.primary], world_position, normal, screen_position
    );
    if (selection.secondary == INVALID_SHADOW_INDEX)
        return visibility;

    const float next_visibility = sample_directional_shadow(
        shadow_atlases, shadow_sampler, shadow_depth_sampler,
        shadow, views[first + selection.secondary], world_position, normal, screen_position
    );
    return lerp(visibility, next_visibility, selection.blend);
}

#endif // OMEGA_SHADOW_CASCADE_HLSLI
