#ifndef OMEGA_FROXEL_FOOTPRINT_HLSLI
#define OMEGA_FROXEL_FOOTPRINT_HLSLI

#include "froxels/froxel_camera.hlsli"
#include "math/sampling_geometry.hlsli"

// Estimate the RMS world-space sampling radius of a froxel.
float froxel_sampling_radius(FroxelCameraConstants camera, FroxelRay center_ray, float2 center_uv,
                             uint2 dimensions, float near_depth, float far_depth)
{
    const float center_depth = (near_depth + far_depth) * 0.5f;
    const float3 center_position = froxel_world_position(center_ray, center_depth);

    const float2 corner_uv = center_uv + 0.5f / float2(dimensions);
    const FroxelRay corner_ray = make_froxel_ray(camera, corner_uv);
    const float3 corner_position = froxel_world_position(corner_ray, center_depth);

    const float3 xy_extent = (corner_position - center_position) * 2.0f;
    const float xy_extent_squared = dot(xy_extent, xy_extent);
    const float z_extent = froxel_ray_distance(center_ray, near_depth, far_depth);

    return uniform_box_rms_radius(xy_extent_squared + z_extent * z_extent);
}

#endif // OMEGA_FROXEL_FOOTPRINT_HLSLI
