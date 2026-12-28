#ifndef OMEGA_FOG_COMPOSITION_COMP_HLSL
#define OMEGA_FOG_COMPOSITION_COMP_HLSL

#include "froxels/froxel_sampling.hlsli"

struct FogCompositionConstants
{
    FroxelCameraConstants camera;
    uint enabled;
};

[[vk::push_constant]]
ConstantBuffer<FogCompositionConstants> constants;

[[vk::binding(0, 0)]]
Texture2D<half4> scene_image;
[[vk::binding(1, 0)]]
Texture2D<float> depth_image;
[[vk::binding(2, 0)]]
Texture3D<half4> integrated_volume;
[[vk::binding(3, 0)]]
RWTexture2D<half4> output_image;
[[vk::binding(4, 0)]]
SamplerState volume_sampler;

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    if (dispatch_id.x >= width || dispatch_id.y >= height)
        return;

    const uint2 pixel = dispatch_id.xy;
    const float4 scene_color = scene_image.Load(int3(pixel, 0));
    if (constants.enabled == 0u)
    {
        output_image[pixel] = scene_color;
        return;
    }

    const float scene_depth = depth_image.Load(int3(pixel, 0));

    const float2 uv = (float2(pixel) + 0.5f) / float2(width, height);
    const FroxelRay ray = make_froxel_ray(constants.camera, uv);
    if (ray.far_depth <= ray.near_depth)
    {
        output_image[pixel] = scene_color;
        return;
    }

    float camera_depth = ray.far_depth;
    // Depth is cleared to 1.0 for sky pixels.
    if (scene_depth < 1.0f)
    {
        const float3 world_position = reconstruct_world_position(constants.camera.inverse_view_projection, uv, scene_depth);
        camera_depth = camera_space_depth(constants.camera.position.xyz, constants.camera.forward.xyz, world_position);
    }

    const float4 identity = float4(0.0f, 0.0f, 0.0f, 1.0f);
    const float4 integrated = sample_froxel_boundary_volume(integrated_volume, volume_sampler, uv,
                                                            constants.camera, ray, camera_depth, identity);
    const float3 scattering = integrated.rgb;
    const float transmittance = saturate(integrated.a);
    const float3 color = scene_color.rgb * transmittance + scattering;
    output_image[pixel] = float4(color, scene_color.a);
}

#endif // OMEGA_FOG_COMPOSITION_COMP_HLSL
