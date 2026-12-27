#ifndef OMEGA_PBR_HLSLI
#define OMEGA_PBR_HLSLI

#include "pbr/pbr_surface.hlsli"
#include "pbr/brdf.hlsli"

#include "lights/lighting.hlsli"
#include "shadows/shadows.hlsli"

float3 evaluate_pbr_light(PbrSurface surface, LightSample light)
{
    return evaluate_pbr_brdf(surface, light.direction, light.radiance);
}

float3 evaluate_pbr_lighting(
    PbrSurface surface,
    float camera_depth,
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

    for (uint i = 0; i < directional_light_count; ++i)
    {
        const DirectionalLight light = directional_lights[i];
        const LightSample sample = sample_directional_light(light);
        const float visibility = evaluate_directional_shadow(
            i, surface.position, surface.normal, camera_depth,
            directional_shadow_lookup, directional_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_pbr_light(surface, sample) * visibility;
    }

    for (uint i = 0; i < point_light_count; ++i)
    {
        const PointLight light = point_lights[i];
        const LightSample sample = sample_point_light(light, surface.position);
        const float visibility = evaluate_point_shadow(
            i, light.position_range.xyz, light.position_range.w,
            surface.position, surface.normal,
            point_shadow_lookup, point_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_pbr_light(surface, sample) * visibility;
    }

    for (uint i = 0; i < spot_light_count; ++i)
    {
        const SpotLight light = spot_lights[i];
        const LightSample sample = sample_spot_light(light, surface.position);
        const float visibility = evaluate_spot_shadow(
            i, surface.position, surface.normal,
            spot_shadow_lookup, spot_shadow_data,
            shadow_views, shadow_atlases,
            shadow_sampler, shadow_depth_sampler, screen_position
        );

        result += evaluate_pbr_light(surface, sample) * visibility;
    }

    return result;
}

#endif // OMEGA_PBR_HLSLI
