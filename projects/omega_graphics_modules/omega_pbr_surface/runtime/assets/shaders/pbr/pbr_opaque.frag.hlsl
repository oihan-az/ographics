#include "pbr/opaque_surface.hlsli"

PSOutput PSMain(PSInput input)
{
    PSOutput output;
    const OpaqueSurfaceSample material = sample_opaque_surface(input);
    const PbrSurface surface = material.surface;
    const float3 emissive = material.emissive;
    const float camera_depth = dot(surface.position - constants.camera_position.xyz, constants.camera_forward.xyz);

    const float3 direct_lighting = evaluate_pbr_lighting(
        surface,
        camera_depth,
        directional_lights, constants.directional_light_count,
        point_lights, constants.point_light_count,
        spot_lights, constants.spot_light_count,
        directional_shadow_lookup,
        spot_shadow_lookup,
        point_shadow_lookup,
        directional_shadow_data,
        spot_shadow_data,
        point_shadow_data,
        shadow_views,
        shadow_atlases,
        shadow_sampler,
        shadow_depth_sampler,
        input.position.xy);

    const float3 indirect_specular = evaluate_specular_ibl(surface, prefiltered_environment, environment_sampler, brdf_lut, brdf_lut_sampler);
    const float3 indirect_diffuse = evaluate_diffuse_ibl(surface, irradiance_map, environment_sampler);

    output.color = float4(direct_lighting + material.occlusion * (indirect_diffuse + indirect_specular) + emissive, 1.0f);
    return output;
}
