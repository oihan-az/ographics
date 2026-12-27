#ifndef OMEGA_SHADOW_MAP_2D_HLSLI
#define OMEGA_SHADOW_MAP_2D_HLSLI

#include "shadows/shadow_atlas.hlsli"

float shadow_linear_depth(float depth, float near_plane, float far_plane, bool perspective)
{
    if (!perspective)
        return near_plane + depth * (far_plane - near_plane);

    return near_plane * far_plane / max(far_plane - depth * (far_plane - near_plane), 1e-6f);
}

float atlas_shadow_compare(
    Texture2D<float> shadow_map,
    SamplerComparisonState shadow_sampler,
    AtlasShadowView view,
    float2 local_uv,
    float reference_depth)
{
    return shadow_map.SampleCmpLevelZero(shadow_sampler, atlas_clamp_uv(view, local_uv), reference_depth);
}

float atlas_shadow_depth(
    Texture2D<float> shadow_map,
    SamplerState depth_sampler,
    AtlasShadowView view,
    float2 local_uv)
{
    return shadow_map.SampleLevel(depth_sampler, atlas_clamp_uv(view, local_uv), 0);
}

float sample_shadow_2d_pcf(
    Texture2D<float> shadow_map,
    SamplerComparisonState shadow_sampler,
    AtlasShadowView view,
    float2 local_uv,
    float reference_depth,
    float radius_texels,
    uint sample_count,
    float2 rotation)
{
    const uint count = shadow_sample_count(sample_count);
    const float inv_resolution = rcp(max(view.distances.w, 1.0f));
    float visibility = 0.0f;

    for (uint i = 0; i < count; ++i)
    {
        const float2 offset = shadow_disk_offset(i, count, rotation) * radius_texels * inv_resolution;
        const float2 tap_uv = local_uv + offset;

        // Outside the shadow projection, consider illuminated
        if (any(tap_uv < 0.0f) || any(tap_uv > 1.0f))
        {
            visibility += 1.0f;
            continue;
        }

        visibility += atlas_shadow_compare(shadow_map, shadow_sampler, view, tap_uv, reference_depth);
    }

    return visibility / float(count);
}

float sample_shadow_2d_pcss(
    Texture2D<float> shadow_map,
    SamplerState depth_sampler,
    SamplerComparisonState shadow_sampler,
    AtlasShadowView view,
    float2 local_uv,
    float reference_depth,
    float near_plane,
    float far_plane,
    bool perspective,
    ShadowFilter filter,
    float2 rotation)
{
    const float light_size = max(filter.parameters.y, 0.0f);
    const float minimum_radius = max(filter.parameters.x, 0.0f);
    const float maximum_radius = max(filter.parameters.z, minimum_radius);
    const float resolution = max(view.distances.w, 1.0f);

    if (light_size <= 0.0f || far_plane <= near_plane || (perspective && near_plane <= 0.0f))
    {
        return sample_shadow_2d_pcf(
            shadow_map, shadow_sampler, view, local_uv, reference_depth,
            minimum_radius, filter.options.z, rotation
        );
    }

    const float receiver_distance = shadow_linear_depth(reference_depth, near_plane, far_plane, perspective);

    const float projection_scale = max(filter.parameters.w, 0.0f);
    float search_radius_uv;

    if (perspective)
    {
        search_radius_uv = light_size * projection_scale / max(receiver_distance, 1e-5f);
    }
    else
    {
        search_radius_uv = tan(light_size) * receiver_distance * projection_scale;
    }

    search_radius_uv = min(search_radius_uv, maximum_radius / resolution);

    const uint blocker_count = shadow_sample_count(filter.options.y);
    float blocker_distance_sum = 0.0f;
    uint blockers = 0u;

    for (uint i = 0; i < blocker_count; ++i)
    {
        const float2 tap_uv = local_uv + shadow_disk_offset(i, blocker_count, rotation) * search_radius_uv;

        if (any(tap_uv < 0.0f) || any(tap_uv > 1.0f))
            continue;

        const float stored_depth = atlas_shadow_depth(shadow_map, depth_sampler, view, tap_uv);
        if (stored_depth < reference_depth)
        {
            blocker_distance_sum += shadow_linear_depth(stored_depth, near_plane, far_plane, perspective);
            ++blockers;
        }
    }

    if (blockers == 0u)
        return 1.0f;

    const float average_blocker_distance = blocker_distance_sum / float(blockers);
    const float separation = max(receiver_distance - average_blocker_distance, 0.0f);

    float penumbra_radius_uv;
    if (perspective)
    {
        const float penumbra_world = light_size * separation / max(average_blocker_distance, 1e-5f);
        penumbra_radius_uv = penumbra_world * projection_scale / max(receiver_distance, 1e-5f);
    }
    else
    {
        penumbra_radius_uv = separation * tan(light_size) * projection_scale;
    }

    const float radius_texels = clamp( penumbra_radius_uv * resolution, minimum_radius, maximum_radius);

    return sample_shadow_2d_pcf(
        shadow_map, shadow_sampler, view, local_uv, reference_depth,
        radius_texels, filter.options.z, rotation
    );
}

float sample_shadow_2d(
    Texture2D<float> shadow_map,
    SamplerComparisonState shadow_sampler,
    SamplerState depth_sampler,
    AtlasShadowHeader shadow,
    AtlasShadowView view,
    float3 world_position,
    float3 normal,
    bool perspective,
    float2 screen_position)
{
    const float3 sample_position = world_position + normal * shadow.parameters.y;

    float2 local_uv;
    float projected_depth;
    if (!atlas_project(view, sample_position, local_uv, projected_depth))
        return 1.0f;

    const float reference_depth = projected_depth - shadow.parameters.x;
    if (shadow.filter.options.x == SHADOW_FILTER_HARD)
    {
        return atlas_shadow_compare(shadow_map, shadow_sampler, view, local_uv, reference_depth);
    }

    const float2 rotation = shadow_rotation(screen_position);
    if (shadow.filter.options.x == SHADOW_FILTER_PCF)
    {
        return sample_shadow_2d_pcf(
            shadow_map, shadow_sampler, view, local_uv, reference_depth,
            shadow.filter.parameters.x, shadow.filter.options.z, rotation
        );
    }

    if (shadow.filter.options.x == SHADOW_FILTER_PCSS)
    {
        ShadowFilter filter = shadow.filter;

        return sample_shadow_2d_pcss(
            shadow_map, depth_sampler, shadow_sampler, view, local_uv,
            reference_depth, view.projection_parameters.x,
            view.projection_parameters.y, perspective, filter, rotation);
    }

    return atlas_shadow_compare(shadow_map, shadow_sampler, view, local_uv, reference_depth);
}

#endif // OMEGA_SHADOW_MAP_2D_HLSLI
