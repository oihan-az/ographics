#ifndef OMEGA_FROXEL_GRID_HLSLI
#define OMEGA_FROXEL_GRID_HLSLI

#include "froxels/froxel_camera.hlsli"
#include "math/exponential_distribution.hlsli"
#include "math/texture_coordinates.hlsli"

float2 froxel_uv(uint2 coordinate, uint2 dimensions, float2 offset)
{
    return texture_sample_uv(coordinate, dimensions, offset);
}

float2 froxel_uv(uint2 coordinate, uint2 dimensions)
{
    return texture_sample_uv(coordinate, dimensions);
}

float froxel_distribution_strength(FroxelCameraConstants camera, FroxelRay ray)
{
    if (ray.near_depth <= 0.0f || ray.far_depth <= ray.near_depth)
        return 0.0f;

    return camera.forward.w * log(ray.far_depth / ray.near_depth);
}

float froxel_depth(FroxelCameraConstants camera, FroxelRay ray, float fraction)
{
    const float strength = froxel_distribution_strength(camera, ray);
    return lerp(ray.near_depth, ray.far_depth, exponential_distribution(fraction, strength));
}

float froxel_depth_fraction(FroxelCameraConstants camera, FroxelRay ray, float depth)
{
    const float range = ray.far_depth - ray.near_depth;
    if (range <= 1e-6f)
        return 0.0f;

    const float fraction = saturate((depth - ray.near_depth) / range);
    const float strength = froxel_distribution_strength(camera, ray);
    return inverse_exponential_distribution(fraction, strength);
}

float froxel_boundary_depth(FroxelCameraConstants camera, FroxelRay ray, uint boundary, uint slice_count)
{
    return froxel_depth(camera, ray, float(boundary) / float(slice_count));
}

float froxel_center_depth(FroxelCameraConstants camera, FroxelRay ray, uint slice, uint slice_count)
{
    const float near_depth = froxel_boundary_depth(camera, ray, slice, slice_count);
    const float far_depth = froxel_boundary_depth(camera, ray, slice + 1u, slice_count);
    return (near_depth + far_depth) * 0.5f;
}

float froxel_sample_depth(FroxelCameraConstants camera, FroxelRay ray, uint slice, uint slice_count, float jitter)
{
    const float near_depth = froxel_boundary_depth(camera, ray, slice, slice_count);
    const float far_depth = froxel_boundary_depth(camera, ray, slice + 1u, slice_count);
    return lerp(near_depth, far_depth, saturate(jitter));
}

// Interpolation of data stored at the centers of depth slices.
float froxel_center_depth_coordinate(FroxelCameraConstants camera, FroxelRay ray, float depth, uint slice_count)
{
    const float fraction = froxel_depth_fraction(camera, ray, depth);
    const uint slice = min(uint(fraction * float(slice_count)), slice_count - 1u);
    const float center = froxel_center_depth(camera, ray, slice, slice_count);

    uint lower = slice;
    uint upper = slice;
    if (depth < center && slice > 0u)
        lower = slice - 1u;
    else if (depth > center && slice + 1u < slice_count)
        upper = slice + 1u;

    const float lower_depth = froxel_center_depth(camera, ray, lower, slice_count);
    const float upper_depth = froxel_center_depth(camera, ray, upper, slice_count);

    const float weight = saturate((depth - lower_depth) / max(upper_depth - lower_depth, 1e-6f));
    const float index = lerp(float(lower), float(upper), weight);
    return (index + 0.5f) / float(slice_count);
}

// Fractional boundary index, interpolated in physical depth within each slice.
float froxel_interpolation_fraction(FroxelCameraConstants camera, FroxelRay ray, float depth, uint slice_count)
{
    const float fraction = froxel_depth_fraction(camera, ray, depth);
    const float slice = fraction * float(slice_count);
    const uint index = min(uint(slice), slice_count - 1u);

    const float near_depth = froxel_boundary_depth(camera, ray, index, slice_count);
    const float far_depth = froxel_boundary_depth(camera, ray, index + 1u, slice_count);
    const float weight = saturate((depth - near_depth) / max(far_depth - near_depth, 1e-6f));
    return (float(index) + weight) / float(slice_count);
}

#endif // OMEGA_FROXEL_GRID_HLSLI
