#ifndef OMEGA_FROXEL_CAMERA_HLSLI
#define OMEGA_FROXEL_CAMERA_HLSLI

#include "../camera/projection.hlsli"

struct FroxelCameraConstants
{
    float4x4 inverse_view_projection;

    // XYZ: world-space camera position
    // W: maximum grid distance
    float4 position;

    // XYZ: world-space camera forward direction
    // W: depth distribution
    float4 forward;
};

struct FroxelRay
{
    float3 near_position;

    // World-space displacement per unit of camera-space depth
    float3 depth_direction;

    float near_depth;
    float far_depth;
};

FroxelRay make_froxel_ray(FroxelCameraConstants camera, float2 uv)
{
    const float3 near_position = reconstruct_world_position(camera.inverse_view_projection, uv, 0.0f);
    const float3 far_position = reconstruct_world_position(camera.inverse_view_projection, uv, 1.0f);
    const float near_depth = camera_space_depth(camera.position.xyz, camera.forward.xyz, near_position);
    const float far_depth = camera_space_depth(camera.position.xyz, camera.forward.xyz, far_position);

    FroxelRay ray;
    ray.near_position = near_position;
    ray.depth_direction = (far_position - near_position) / max(far_depth - near_depth, 1e-6f);
    ray.near_depth = near_depth;
    ray.far_depth = max(near_depth, min(far_depth, camera.position.w));

    return ray;
}

float3 froxel_world_position(FroxelRay ray, float depth)
{
    return ray.near_position + ray.depth_direction * (depth - ray.near_depth);
}

float3 froxel_view_direction(FroxelRay ray)
{
    return -normalize(ray.depth_direction);
}

float froxel_ray_distance(FroxelRay ray, float near_depth, float far_depth)
{
    return max(far_depth - near_depth, 0.0f) * length(ray.depth_direction);
}

#endif // OMEGA_FROXEL_CAMERA_HLSLI
