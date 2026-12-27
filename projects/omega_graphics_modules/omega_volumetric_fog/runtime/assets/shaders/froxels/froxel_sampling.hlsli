#ifndef OMEGA_FROXEL_SAMPLING_HLSLI
#define OMEGA_FROXEL_SAMPLING_HLSLI

#include "froxels/froxel_grid.hlsli"

// Data is stored at the far boundary of each slice. The caller supplies
// the value at the first near boundary, which is not stored in the texture.
float4 sample_froxel_boundary_volume(Texture3D<half4> volume, SamplerState volume_sampler, float2 uv,
                                    FroxelCameraConstants camera, FroxelRay ray, float camera_depth,
                                    float4 near_boundary_value)
{
    uint width, height, depth;
    volume.GetDimensions(width, height, depth);

    const float fraction = froxel_interpolation_fraction(camera, ray, camera_depth, depth);
    const float slice = fraction * float(depth);
    const float volume_z = clamp(slice - 0.5f, 0.5f, float(depth) - 0.5f) / float(depth);
    const float4 value = volume.SampleLevel(volume_sampler, float3(uv, volume_z), 0.0f);
    return lerp(near_boundary_value, value, saturate(slice));
}

#endif // OMEGA_FROXEL_SAMPLING_HLSLI
