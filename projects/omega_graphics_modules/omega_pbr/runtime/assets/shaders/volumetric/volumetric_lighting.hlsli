#ifndef OMEGA_VOLUMETRIC_LIGHTING_HLSLI
#define OMEGA_VOLUMETRIC_LIGHTING_HLSLI

#include "../medium/scattering.hlsli"
#include "../medium/medium.hlsli"
#include "../lights/lighting.hlsli"
#include "../lights/spot_light_filter.hlsli"
#include "../shadows/shadows.hlsli"

float3 evaluate_volumetric_lighting(
    float3 world_position,
    float3 view_direction,
    float camera_depth,
    VolumetricMedium medium,
    float regularization_radius_squared,
    float3 center_position,
    float cone_filter_radius,
    SpotConeFilterSettings cone_filter,
    StructuredBuffer<DirectionalLight> directional_lights,
    uint directional_light_count,
    StructuredBuffer<PointLight> point_lights,
    uint point_light_count,
    StructuredBuffer<SpotLight> spot_lights,
    uint spot_light_count,
    StructuredBuffer<ShadowLookup> directional_shadow_lookup,
    StructuredBuffer<ShadowLookup> spot_shadow_lookup,
    StructuredBuffer<ShadowLookup> point_shadow_lookup,
    StructuredBuffer<AtlasShadowHeader> directional_shadow_data,
    StructuredBuffer<AtlasShadowHeader> spot_shadow_data,
    StructuredBuffer<AtlasShadowHeader> point_shadow_data,
    StructuredBuffer<AtlasShadowView> shadow_views,
    Texture2D<float> shadow_atlases[],
    SamplerComparisonState shadow_sampler,
    SamplerState shadow_depth_sampler,
    float2 screen_position)
{
    float3 result = 0.0f;
    const float3 normal = float3(0.0f, 0.0f, 0.0f);

    for (uint i = 0u; i < directional_light_count; ++i)
    {
        const DirectionalLight light = directional_lights[i];
        const LightSample sample = sample_directional_light(light);
        if (!any(sample.radiance > 0.0f))
            continue;

        const float visibility = evaluate_directional_shadow(
            i, world_position, normal, camera_depth,
            directional_shadow_lookup, directional_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_volumetric_light(sample, view_direction, medium.anisotropy) * visibility;
    }

    for (uint i = 0u; i < point_light_count; ++i)
    {
        const PointLight light = point_lights[i];
        const LightSample sample = sample_point_light(light, world_position, regularization_radius_squared);
        if (!any(sample.radiance > 0.0f))
            continue;

        const float visibility = evaluate_point_shadow(
            i, light.position_range.xyz, light.position_range.w,
            world_position, normal,
            point_shadow_lookup, point_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_volumetric_light(sample, view_direction, medium.anisotropy) * visibility;
    }

    for (uint i = 0u; i < spot_light_count; ++i)
    {
        const SpotLight light = spot_lights[i];
        const float cone_override = spot_light_cone_override(light, world_position, center_position,
                                                            cone_filter_radius, cone_filter);
        const LightSample sample = sample_spot_light(light, world_position, regularization_radius_squared, cone_override);
        if (!any(sample.radiance > 0.0f))
            continue;

        const float visibility = evaluate_spot_shadow(
            i, world_position, normal,
            spot_shadow_lookup, spot_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_volumetric_light(sample, view_direction, medium.anisotropy) * visibility;
    }

    return result * scattering_coefficient(medium);
}

#endif // OMEGA_VOLUMETRIC_LIGHTING_HLSLI
