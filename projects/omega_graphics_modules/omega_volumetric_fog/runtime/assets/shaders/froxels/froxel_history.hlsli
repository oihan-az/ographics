#ifndef OMEGA_FROXEL_HISTORY_HLSLI
#define OMEGA_FROXEL_HISTORY_HLSLI

#include "froxels/froxel_grid.hlsli"

struct FroxelHistoryData
{
    float4x4 view_projection;
    float4 position;

    // XYZ: previous camera forward direction
    // W: previous depth distribution
    float4 forward;

    // X: near depth
    // Y: far depth
    // Z: current sample blend factor
    // W: history validity
    float4 parameters;
};

bool froxel_history_valid(FroxelHistoryData history)
{
    return history.parameters.w > 0.5f && history.parameters.y > history.parameters.x;
}

bool reproject_froxel(FroxelHistoryData history, float3 world_position, uint slice_count, out float3 history_uvw)
{
    history_uvw = 0.0f;
    if (!froxel_history_valid(history))
        return false;

    float3 ndc;
    if (!project_world_position(history.view_projection, world_position, ndc))
        return false;

    const float2 uv = ndc_to_uv(ndc.xy);
    if (any(uv < 0.0f) || any(uv > 1.0f) || ndc.z < 0.0f || ndc.z > 1.0f)
        return false;

    const float camera_depth = camera_space_depth(history.position.xyz, history.forward.xyz, world_position);
    const float near_depth = history.parameters.x;
    const float far_depth = history.parameters.y;
    if (camera_depth < near_depth || camera_depth > far_depth)
        return false;

    FroxelCameraConstants previous_camera = (FroxelCameraConstants) 0;
    previous_camera.forward = history.forward;

    FroxelRay previous_ray = (FroxelRay) 0;
    previous_ray.near_depth = near_depth;
    previous_ray.far_depth = far_depth;

    const float w = froxel_center_depth_coordinate(previous_camera, previous_ray, camera_depth, slice_count);
    history_uvw = float3(uv, w);
    return true;
}

// Generic history accumulation for center-sampled RGBA froxel data.
float4 accumulate_froxel_history(Texture3D<half4> history_volume, SamplerState history_sampler,
                                 FroxelHistoryData history, float3 world_position, float4 current_sample, uint slice_count)
{
    float3 history_uvw;
    if (!reproject_froxel(history, world_position, slice_count, history_uvw))
        return current_sample;

    const float4 history_sample = history_volume.SampleLevel(history_sampler, history_uvw, 0.0f);
    const float blend_factor = saturate(history.parameters.z);
    return lerp(history_sample, current_sample, blend_factor);
}

#endif // OMEGA_FROXEL_HISTORY_HLSLI
