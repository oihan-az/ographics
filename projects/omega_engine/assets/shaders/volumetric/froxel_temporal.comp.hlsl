#ifndef OMEGA_FROXEL_TEMPORAL_COMP_HLSL
#define OMEGA_FROXEL_TEMPORAL_COMP_HLSL

#include "../froxels/froxel_grid.hlsli"
#include "../froxels/froxel_history.hlsli"
#include "../filters/texture_3d_statistics.hlsli"
#include "../temporal/history_rectification.hlsli"

struct FroxelTemporalConstants
{
    FroxelCameraConstants camera;

    float variance_gamma;
    float absolute_uncertainty;
    float relative_uncertainty;
    uint variance_clipping_enabled;
};

[[vk::push_constant]]
ConstantBuffer<FroxelTemporalConstants> constants;

// Set 0: Froxel resources
[[vk::binding(0, 0)]]
Texture3D<half4> raw_scattering_volume;
[[vk::binding(1, 0)]]
Texture3D<half4> history_volume;
[[vk::binding(2, 0)]]
RWTexture3D<half4> scattering_volume;
[[vk::binding(3, 0)]]
SamplerState history_sampler;
[[vk::binding(4, 0)]]
StructuredBuffer<FroxelHistoryData> history_data;

[numthreads(4, 4, 4)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height, depth;
    raw_scattering_volume.GetDimensions(width, height, depth);
    const uint3 dimensions = uint3(width, height, depth);
    if (any(dispatch_id >= dimensions))
        return;

    const float4 current_sample = float4(raw_scattering_volume.Load(int4(int3(dispatch_id), 0)));

    const FroxelHistoryData history = history_data[0];
    const float blend_factor = saturate(history.parameters.z);

    // History is unavailable or accumulation is disabled
    if (!froxel_history_valid(history) || blend_factor >= 1.0f)
    {
        scattering_volume[dispatch_id] = current_sample;
        return;
    }

    // Reconstruct the unjittered froxel center
    const float2 center_uv = froxel_uv(dispatch_id.xy, dimensions.xy);
    const FroxelRay center_ray = make_froxel_ray(constants.camera, center_uv);
    if (center_ray.far_depth <= center_ray.near_depth)
    {
        scattering_volume[dispatch_id] = current_sample;
        return;
    }

    const float center_depth = froxel_center_depth(constants.camera, center_ray, dispatch_id.z, depth);
    const float3 center_position = froxel_world_position(center_ray, center_depth);

    // Reproject the current froxel into the previous volume
    float3 history_uvw;
    if (!reproject_froxel(history, center_position, depth, history_uvw))
    {
        scattering_volume[dispatch_id] = current_sample;
        return;
    }

    const float4 history_sample = float4(history_volume.SampleLevel(history_sampler, history_uvw, 0.0f));
    if (!all(isfinite(history_sample)))
    {
        scattering_volume[dispatch_id] = current_sample;
        return;
    }

    float3 corrected_history = history_sample.rgb;

    // Estimate plausible scattering values from the current neighborhood
    if (constants.variance_clipping_enabled != 0u)
    {
        const SampleStatistics3 statistics =
            sample_texture_3d_axial_rgb_statistics(
                raw_scattering_volume,
                dispatch_id,
                dimensions,
                current_sample.rgb
            );

        const float3 uncertainty = history_uncertainty(
            statistics.mean,
            sample_standard_deviation(statistics),
            constants.absolute_uncertainty,
            constants.relative_uncertainty
        );

        corrected_history = max(
            0.0f,
            clip_history_variance(
                history_sample.rgb,
                statistics.mean.rgb,
                uncertainty.rgb,
                constants.variance_gamma
            )
        );
    }

    // Only rectify scattering
    // Extinction retains its original history
    scattering_volume[dispatch_id] = float4(
        lerp(corrected_history, current_sample.rgb, blend_factor),
        lerp(history_sample.a, current_sample.a, blend_factor)
    );
}

#endif // OMEGA_FROXEL_TEMPORAL_COMP_HLSL