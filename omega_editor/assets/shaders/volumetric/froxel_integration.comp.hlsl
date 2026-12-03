#ifndef OMEGA_FROXEL_INTEGRATION_COMP_HLSL
#define OMEGA_FROXEL_INTEGRATION_COMP_HLSL

#include "../froxels/froxel_grid.hlsli"
#include "../medium/segment_integration.hlsli"
#include "../filters/texture_3d_filter.hlsli"

struct FroxelIntegrationConstants
{
    FroxelCameraConstants camera;

    // X: global spatial filter strength
    // YZW: XYZ axis multipliers
    float4 filtering;
};

[[vk::push_constant]]
ConstantBuffer<FroxelIntegrationConstants> constants;

[[vk::binding(0, 0)]]
Texture3D<half4> scattering_volume;
[[vk::binding(1, 0)]]
RWTexture3D<half4> integrated_volume;
[[vk::binding(2, 0)]]
SamplerState volume_sampler;

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height, depth;
    integrated_volume.GetDimensions(width, height, depth);
    if (any(dispatch_id.xy >= uint2(width, height)))
        return;

    const uint3 dimensions = uint3(width, height, depth);
    const float2 uv = froxel_uv(dispatch_id.xy, dimensions.xy);
    const FroxelRay ray = make_froxel_ray(constants.camera, uv);

    float4 accumulated = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float near_depth = ray.near_depth;
    const float ray_scale = length(ray.depth_direction);
    const float3 filter_strength = saturate(constants.filtering.x) * saturate(constants.filtering.yzw);

    for (uint z = 0u; z < depth; ++z)
    {
        const float far_depth = froxel_boundary_depth(constants.camera, ray, z + 1u, depth);
        const float distance = max(far_depth - near_depth, 0.0f) * ray_scale;
        const uint3 coordinate = uint3(dispatch_id.xy, z);

        const float4 scattering = sample_texture_3d_binomial(scattering_volume, volume_sampler, coordinate,
                                                            dimensions, filter_strength);
        accumulated = integrate_volumetric_segment(accumulated, scattering, distance);
        integrated_volume[coordinate] = accumulated;

        near_depth = far_depth;
    }
}

#endif // OMEGA_FROXEL_INTEGRATION_COMP_HLSL
