#ifndef OMEGA_POINT_SHADOW_HLSLI
#define OMEGA_POINT_SHADOW_HLSLI

#include "shadows/shadow_atlas.hlsli"

uint point_shadow_face(float3 direction)
{
    const float3 axis = abs(direction);
    if (axis.x >= axis.y && axis.x >= axis.z)
        return direction.x >= 0.0f ? 0u : 1u;
    if (axis.y >= axis.z)
        return direction.y >= 0.0f ? 2u : 3u;
    return direction.z >= 0.0f ? 4u : 5u;
}

float point_shadow_linear_major_depth(float depth, float near_plane, float far_plane)
{
    return near_plane * far_plane / max(far_plane - depth * (far_plane - near_plane), 1e-6f);
}

void point_shadow_basis(
    float3 direction,
    out float3 tangent,
    out float3 bitangent)
{
    const float3 up = abs(direction.y) < 0.999f
                      ? float3(0.0f, 1.0f, 0.0f)
                      : float3(1.0f, 0.0f, 0.0f);
    tangent = normalize(cross(up, direction));
    bitangent = cross(direction, tangent);
}

float3 point_shadow_offset_direction(
    float3 direction,
    float3 tangent,
    float3 bitangent,
    float2 disk_offset,
    float angular_radius)
{
    return normalize(direction + (tangent * disk_offset.x + bitangent * disk_offset.y) * angular_radius);
}

bool point_atlas_project(
    StructuredBuffer<AtlasShadowView> views,
    uint first_view,
    float3 light_position,
    float3 sample_direction,
    float receiver_distance,
    out AtlasShadowView view,
    out float2 local_uv,
    out float projected_depth)
{
    const uint face = point_shadow_face(sample_direction);
    view = views[first_view + face];

    if (view.indices.x == INVALID_SHADOW_INDEX)
    {
        local_uv = 0.0f;
        projected_depth = 1.0f;
        return false;
    }

    const float3 sample_position = light_position + sample_direction * receiver_distance;

    return atlas_project(view, sample_position, local_uv, projected_depth);
}

float point_atlas_compare(
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    AtlasShadowView view,
    float2 local_uv,
    float projected_depth,
    float depth_bias)
{
    return shadow_atlases[NonUniformResourceIndex(view.indices.x)].SampleCmpLevelZero(shadow_sampler, atlas_clamp_uv(view, local_uv), projected_depth - depth_bias);
}

float sample_point_shadow_pcf(
    Texture2D<float> shadow_atlases[],
    StructuredBuffer<AtlasShadowView> views,
    SamplerComparisonState shadow_sampler,
    uint first_view,
    float3 light_position,
    float3 light_to_fragment,
    float depth_bias,
    float resolution,
    float radius_texels,
    uint sample_count,
    float2 rotation)
{
    const float receiver_distance = length(light_to_fragment);
    const float3 direction = light_to_fragment / receiver_distance;
    float3 tangent, bitangent;
    point_shadow_basis(direction, tangent, bitangent);

    const float angular_radius = max(radius_texels, 0.0f) * 2.0f / max(resolution, 1.0f);

    const uint count = shadow_sample_count(sample_count);
    float visibility = 0.0f;

    for (uint i = 0u; i < count; ++i)
    {
        const float3 sample_direction = point_shadow_offset_direction(
            direction, tangent, bitangent,
            shadow_disk_offset(i, count, rotation), angular_radius
        );

        AtlasShadowView tap_view;
        float2 local_uv;
        float reference_depth;
        if (!point_atlas_project(
            views, first_view, light_position, sample_direction,
            receiver_distance, tap_view, local_uv, reference_depth))
        {
            visibility += 1.0f;
            continue;
        }

        visibility += point_atlas_compare(shadow_atlases, shadow_sampler, tap_view, local_uv, reference_depth, depth_bias);
    }

    return visibility / float(count);
}

float sample_point_shadow_pcss(
    Texture2D<float> shadow_atlases[],
    StructuredBuffer<AtlasShadowView> views,
    SamplerState depth_sampler,
    SamplerComparisonState shadow_sampler,
    AtlasShadowHeader shadow,
    float3 light_position,
    float3 light_to_fragment,
    float near_plane,
    float far_plane,
    float resolution,
    float2 rotation)
{
    const uint first_view = shadow.view_range.x;
    const float receiver_distance = length(light_to_fragment);
    const float3 direction = light_to_fragment / receiver_distance;

    const float light_radius = max(shadow.filter.parameters.y, 0.0f);
    const float minimum_radius = max(shadow.filter.parameters.x, 0.0f);
    const float maximum_radius = max(shadow.filter.parameters.z, minimum_radius);

    // Fall back to PCF
    if (light_radius <= 0.0f || near_plane <= 0.0f || far_plane <= near_plane)
    {
        return sample_point_shadow_pcf(
            shadow_atlases, views, shadow_sampler,
            first_view, light_position, light_to_fragment,
            shadow.parameters.x, resolution, minimum_radius,
            shadow.filter.options.z, rotation
        );
    }

    float3 tangent, bitangent;
    point_shadow_basis(direction, tangent, bitangent);

    const float search_angle = min(
        light_radius / max(receiver_distance, 1e-5f),
        maximum_radius * 2.0f / max(resolution, 1.0f));

    const uint blocker_count = shadow_sample_count(shadow.filter.options.y);
    float blocker_distance_sum = 0.0f;
    uint blockers = 0u;
    for (uint i = 0u; i < blocker_count; ++i)
    {
        const float3 sample_direction = point_shadow_offset_direction(
            direction, tangent, bitangent,
            shadow_disk_offset(i, blocker_count, rotation), search_angle
        );

        AtlasShadowView tap_view;
        float2 local_uv;
        float projected_depth;
        if (!point_atlas_project(
            views, first_view, light_position, sample_direction,
            receiver_distance, tap_view, local_uv, projected_depth))
        {
            continue;
        }

        const float stored_depth = shadow_atlases[NonUniformResourceIndex(tap_view.indices.x)].SampleLevel(depth_sampler, atlas_clamp_uv(tap_view, local_uv), 0);

        if (stored_depth >= projected_depth - shadow.parameters.x)
            continue;

        const float major_distance = point_shadow_linear_major_depth(
            stored_depth, near_plane, far_plane);
        const float major_component = max(max(abs(sample_direction.x), abs(sample_direction.y)), abs(sample_direction.z));

        const float blocker_distance = major_distance / max(major_component, 1e-5f);
        blocker_distance_sum += blocker_distance;
        ++blockers;
    }

    if (blockers == 0u)
        return 1.0f;

    const float average_blocker_distance = blocker_distance_sum / float(blockers);
    const float separation = max(receiver_distance - average_blocker_distance, 0.0f);
    const float penumbra_world = light_radius * separation / max(average_blocker_distance, 1e-5f);
    const float penumbra_angle = penumbra_world / max(receiver_distance, 1e-5f);
    const float radius_texels = clamp(penumbra_angle * resolution * 0.5f, minimum_radius, maximum_radius);

    return sample_point_shadow_pcf(
        shadow_atlases, views, shadow_sampler,
        first_view, light_position, light_to_fragment,
        shadow.parameters.x, resolution, radius_texels,
        shadow.filter.options.z, rotation
    );
}

float sample_point_shadow(
    Texture2D<float> shadow_atlases[],
    StructuredBuffer<AtlasShadowView> views,
    SamplerComparisonState shadow_sampler,
    SamplerState depth_sampler,
    AtlasShadowHeader shadow,
    float3 light_position,
    float light_range,
    float3 world_position,
    float3 normal,
    float2 screen_position)
{
    if (!atlas_shadow_valid(shadow) || shadow.view_range.y != 6u)
        return 1.0f;

    const float3 biased_position = world_position + normal * shadow.parameters.y;
    const float3 light_to_fragment = biased_position - light_position;
    const float receiver_distance = length(light_to_fragment);
    if (receiver_distance < 1e-5f || receiver_distance >= light_range)
        return 1.0f;

    const uint first_view = shadow.view_range.x;
    const float near_plane = views[first_view].projection_parameters.x;
    if (near_plane > 0.0f && receiver_distance <= near_plane)
        return 1.0f;

    const float resolution = views[first_view].distances.w;
    const float3 direction = light_to_fragment / receiver_distance;

    if (shadow.filter.options.x == SHADOW_FILTER_HARD)
    {
        AtlasShadowView view;
        float2 local_uv;
        float projected_depth;
        if (!point_atlas_project(
            views, first_view, light_position, direction,
            receiver_distance, view, local_uv, projected_depth))
        {
            return 1.0f;
        }

        return point_atlas_compare(
            shadow_atlases, shadow_sampler, view,
            local_uv, projected_depth, shadow.parameters.x
        );
    }

    const float2 rotation = shadow_rotation(screen_position);

    if (shadow.filter.options.x == SHADOW_FILTER_PCF)
    {
        return sample_point_shadow_pcf(
            shadow_atlases, views, shadow_sampler,
            first_view, light_position, light_to_fragment,
            shadow.parameters.x, resolution, shadow.filter.parameters.x,
            shadow.filter.options.z, rotation
        );
    }

    if (shadow.filter.options.x == SHADOW_FILTER_PCSS)
    {
        return sample_point_shadow_pcss(
            shadow_atlases, views, depth_sampler, shadow_sampler,
            shadow, light_position, light_to_fragment,
            near_plane, light_range, resolution, rotation
        );
    }

    AtlasShadowView view;
    float2 local_uv;
    float projected_depth;
    if (!point_atlas_project(
        views, first_view, light_position, direction,
        receiver_distance, view, local_uv, projected_depth))
    {
        return 1.0f;
    }

    return point_atlas_compare(
        shadow_atlases, shadow_sampler, view,
        local_uv, projected_depth, shadow.parameters.x
    );
}

#endif // OMEGA_POINT_SHADOW_HLSLI
