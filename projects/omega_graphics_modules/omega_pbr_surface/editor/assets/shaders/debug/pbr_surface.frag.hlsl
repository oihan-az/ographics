#include "pbr/opaque_surface.hlsli"

float3 inspect_light(PbrSurface surface, LightSample light, float visibility, uint mode)
{
    if (mode == 17u) return visibility.xxx;
    const PbrBrdfTerms terms = evaluate_pbr_terms(surface, light.direction);
    if (mode == 14u) return terms.fresnel;
    if (mode == 15u) return terms.distribution.xxx;
    if (mode == 16u) return terms.geometry.xxx;
    const float3 response = mode == 10u ? terms.diffuse : terms.specular;
    return response * light.radiance * terms.NdotL * visibility;
}

float3 inspect_lighting(PbrSurface surface, float2 screen_position, uint mode, uint kind, uint index)
{
    const float camera_depth = dot(surface.position - constants.camera_position.xyz, constants.camera_forward.xyz);
    const bool single_light = mode >= 14u;
    float3 result = 0.0f;

    if (!single_light || kind == 0u)
    {
        const uint count = constants.directional_light_count;
        const uint first = single_light ? index : 0u;
        const uint end_index = single_light ? min(index + 1u, count) : count;
        for (uint i = first; i < end_index; ++i)
        {
            const DirectionalLight light = directional_lights[i];
            const LightSample sample = sample_directional_light(light);
            const float visibility = (single_light && mode != 17u) ? 1.0f : evaluate_directional_shadow(
                i, surface.position, surface.normal, camera_depth,
                directional_shadow_lookup, directional_shadow_data,
                shadow_views, shadow_atlases,
                shadow_sampler, shadow_depth_sampler, screen_position
            );
            result += inspect_light(surface, sample, visibility, mode);
        }
    }

    if (!single_light || kind == 1u)
    {
        const uint count = constants.point_light_count;
        const uint first = single_light ? index : 0u;
        const uint end_index = single_light ? min(index + 1u, count) : count;
        for (uint i = first; i < end_index; ++i)
        {
            const PointLight light = point_lights[i];
            const LightSample sample = sample_point_light(light, surface.position);
            const float visibility = (single_light && mode != 17u) ? 1.0f : evaluate_point_shadow(
                i, light.position_range.xyz, light.position_range.w,
                surface.position, surface.normal,
                point_shadow_lookup, point_shadow_data,
                shadow_views, shadow_atlases,
                shadow_sampler, shadow_depth_sampler, screen_position
            );
            result += inspect_light(surface, sample, visibility, mode);
        }
    }

    if (!single_light || kind == 2u)
    {
        const uint count = constants.spot_light_count;
        const uint first = single_light ? index : 0u;
        const uint end_index = single_light ? min(index + 1u, count) : count;
        for (uint i = first; i < end_index; ++i)
        {
            const SpotLight light = spot_lights[i];
            const LightSample sample = sample_spot_light(light, surface.position);
            const float visibility = (single_light && mode != 17u) ? 1.0f : evaluate_spot_shadow(
                i, surface.position, surface.normal,
                spot_shadow_lookup, spot_shadow_data,
                shadow_views, shadow_atlases,
                shadow_sampler, shadow_depth_sampler, screen_position
            );
            result += inspect_light(surface, sample, visibility, mode);
        }
    }

    return result;
}

PSOutput PSMain(PSInput input)
{
    // The editor fills the spare fourth word of the light-count block.
    const uint key = constants.padding;
    const uint mode = key & 255u;
    const uint kind = (key >> 8) & 3u;
    const uint index = key >> 10;
    const OpaqueSurfaceSample material = sample_opaque_surface(input);
    const PbrSurface surface = material.surface;
    float3 value = 0.0f;
    switch (mode)
    {
        case 1: value = surface.base_color; break;
        case 2: value = surface.metallic; break;
        case 3: value = material.authored_roughness; break;
        case 4: value = surface.roughness; break;
        case 5: value = max(0.0f, surface.roughness - max(material.authored_roughness, 0.04f)); break;
        case 6: value = normalize(surface.normal) * 0.5f + 0.5f; break;
        case 7:
            value = fresnel_roughness(saturate(dot(normalize(surface.normal), surface.view_direction)),
                                      base_reflectance(surface.base_color, surface.metallic), surface.roughness);
            break;
        case 8: value = material.mip_variance / (1.0f + material.mip_variance); break;
        case 9: value = material.emissive; break;
        case 12: value = evaluate_diffuse_ibl(surface, irradiance_map, environment_sampler); break;
        case 13:
            value = evaluate_specular_ibl(surface, prefiltered_environment, environment_sampler,
                                          brdf_lut, brdf_lut_sampler);
            break;
        case 10: case 11: case 14: case 15: case 16: case 17:
            value = inspect_lighting(surface, input.position.xy, mode, kind, index);
            break;
    }
    PSOutput output;
    output.color = float4(value, 1.0f);
    return output;
}
