#ifndef OMEGA_FROXEL_INJECTION_COMP_HLSL
#define OMEGA_FROXEL_INJECTION_COMP_HLSL

#include "../froxels/froxel_grid.hlsli"
#include "../froxels/froxel_footprint.hlsli"
#include "../froxels/froxel_history.hlsli"
#include "../noise/interleaved_gradient_noise.hlsli"
#include "../noise/stratified_temporal_noise.hlsli"
#include "fog_medium.hlsli"
#include "volumetric_lighting.hlsli"

struct FroxelInjectionConstants
{
    FroxelCameraConstants camera;

    // XYZ: scattering albedo, W: anisotropy
    float4 medium;

    uint directional_light_count;
    uint point_light_count;
    uint spot_light_count;
    float extinction;

    float base_height;
    float height_falloff;
    float jitter_strength;
    uint frame_index;

    // X: punctual attenuation scale, Y: spotlight cone filter scale
    // Z: cone filter start, W: cone filter end
    float4 lighting;

    // Quadrature orders
    uint spot_cone_axial_samples;
    uint spot_cone_angular_samples;
    uint2 lighting_padding;
};

[[vk::push_constant]]
ConstantBuffer<FroxelInjectionConstants> constants;

// Set 0: Froxel resources
[[vk::binding(0, 0)]]
RWTexture3D<half4> scattering_volume;
[[vk::binding(1, 0)]]
Texture3D<half4> history_volume;
[[vk::binding(2, 0)]]
SamplerState history_sampler;
[[vk::binding(3, 0)]]
StructuredBuffer<FroxelHistoryData> history_data;

// Set 1: Shared light resources
[[vk::binding(0, 1)]]
StructuredBuffer<DirectionalLight> directional_lights;
[[vk::binding(1, 1)]]
StructuredBuffer<PointLight> point_lights;
[[vk::binding(2, 1)]]
StructuredBuffer<SpotLight> spot_lights;

// Set 2: Shared shadow metadata
[[vk::binding(0, 2)]]
StructuredBuffer<AtlasShadowHeader> directional_shadow_data;
[[vk::binding(1, 2)]]
StructuredBuffer<AtlasShadowHeader> spot_shadow_data;
[[vk::binding(2, 2)]]
StructuredBuffer<AtlasShadowHeader> point_shadow_data;
[[vk::binding(3, 2)]]
StructuredBuffer<ShadowLookup> directional_shadow_lookup;
[[vk::binding(4, 2)]]
StructuredBuffer<ShadowLookup> spot_shadow_lookup;
[[vk::binding(5, 2)]]
StructuredBuffer<ShadowLookup> point_shadow_lookup;
[[vk::binding(6, 2)]]
SamplerComparisonState shadow_sampler;
[[vk::binding(7, 2)]]
SamplerState shadow_depth_sampler;
[[vk::binding(8, 2)]]
StructuredBuffer<AtlasShadowView> shadow_views;

// Set 3: Shared shadow atlas pages
[[vk::binding(0, 3)]]
Texture2D<float> shadow_atlases[];

[numthreads(4, 4, 4)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height, depth;
    scattering_volume.GetDimensions(width, height, depth);
    if (any(dispatch_id >= uint3(width, height, depth)))
        return;

    if (constants.extinction <= 0.0f)
    {
        scattering_volume[dispatch_id] = 0.0f;
        return;
    }

    const uint2 dimensions = uint2(width, height);
    const float3 noise = stratified_temporal_noise(interleaved_gradient_noise_3d(float3(dispatch_id)), constants.frame_index);
    const float3 jitter = lerp(float3(0.5f, 0.5f, 0.5f), noise, saturate(constants.jitter_strength));

    const float2 uv = froxel_uv(dispatch_id.xy, dimensions, jitter.xy);
    const FroxelRay ray = make_froxel_ray(constants.camera, uv);
    if (ray.far_depth <= ray.near_depth)
    {
        scattering_volume[dispatch_id] = 0.0f;
        return;
    }

    const float camera_depth = froxel_sample_depth(constants.camera, ray, dispatch_id.z, depth, jitter.z);
    const float3 world_position = froxel_world_position(ray, camera_depth);
    const VolumetricMedium medium = sample_volumetric_medium(
        world_position, constants.extinction, constants.medium.xyz,
        constants.medium.w, constants.base_height, constants.height_falloff
    );
    const float3 view_direction = froxel_view_direction(ray);

    const float2 center_uv = froxel_uv(dispatch_id.xy, dimensions);
    const FroxelRay center_ray = make_froxel_ray(constants.camera, center_uv);
    const float center_near_depth = froxel_boundary_depth(constants.camera, center_ray, dispatch_id.z, depth);
    const float center_far_depth = froxel_boundary_depth(constants.camera, center_ray, dispatch_id.z + 1u, depth);
    const float center_depth = (center_near_depth + center_far_depth) * 0.5f;
    const float3 center_position = froxel_world_position(center_ray, center_depth);

    float3 scattering = 0.0f;
    if (medium.extinction > 0.0f)
    {
        const bool regularize_attenuation = constants.lighting.x > 0.0f &&
                                            (constants.point_light_count > 0u || constants.spot_light_count > 0u);
        const bool filter_spot_cone = constants.lighting.y > 0.0f && constants.spot_light_count > 0u;

        float sampling_radius = 0.0f;
        if (regularize_attenuation || filter_spot_cone)
        {
            sampling_radius = froxel_sampling_radius(constants.camera, center_ray, center_uv, dimensions,
                                                    center_near_depth, center_far_depth);
        }

        const float regularization_radius = sampling_radius * constants.lighting.x;
        const float regularization_radius_squared = regularization_radius * regularization_radius;
        const float cone_filter_radius = uniform_sphere_radius_from_rms(sampling_radius) * constants.lighting.y;

        SpotConeFilterSettings cone_filter;
        cone_filter.start = constants.lighting.z;
        cone_filter.end = constants.lighting.w;
        cone_filter.axial_samples = constants.spot_cone_axial_samples;
        cone_filter.angular_samples = constants.spot_cone_angular_samples;

        scattering = evaluate_volumetric_lighting(
            world_position, view_direction, camera_depth, medium,
            regularization_radius_squared, center_position, cone_filter_radius, cone_filter,
            directional_lights, constants.directional_light_count,
            point_lights, constants.point_light_count,
            spot_lights, constants.spot_light_count,
            directional_shadow_lookup, spot_shadow_lookup, point_shadow_lookup,
            directional_shadow_data, spot_shadow_data, point_shadow_data,
            shadow_views, shadow_atlases, shadow_sampler, shadow_depth_sampler,
            float2(dispatch_id.xy)
        );
    }

    const float4 current_sample = float4(scattering, medium.extinction);
    const float4 accumulated = accumulate_froxel_history(
        history_volume, history_sampler, history_data[0], center_position, current_sample, depth
    );

    scattering_volume[dispatch_id] = accumulated;
}

#endif // OMEGA_FROXEL_INJECTION_COMP_HLSL
