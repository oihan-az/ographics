#include "froxels/froxel_sampling.hlsli"
#include "filters/texture_3d_filter.hlsli"

struct ViewConstants
{
    FroxelCameraConstants camera;
    float4 options; // Mode, slice (-1 for scene depth), exposure multiplier, reference extinction
    float4 filtering;
};

[[vk::push_constant]] ConstantBuffer<ViewConstants> constants;
[[vk::binding(0, 0)]] [[vk::image_format("rgba8")]] RWTexture2D<unorm float4> output_image;
[[vk::binding(1, 0)]] Texture2D<float> depth_image;
[[vk::binding(2, 0)]] Texture3D<half4> injected_volume;
[[vk::binding(3, 0)]] Texture3D<half4> resolved_volume;
[[vk::binding(4, 0)]] Texture3D<half4> integrated_volume;
[[vk::binding(5, 0)]] SamplerState volume_sampler;

static const uint INJECTED = 1u;
static const uint EXTINCTION = 2u;
static const uint TEMPORAL = 3u;
static const uint DIFFERENCE = 4u;
static const uint FILTERED = 5u;
static const uint INTEGRATED = 6u;
static const uint TRANSMITTANCE = 7u;

float3 preview(float3 radiance)
{
    const float3 value = max(radiance, 0.0f) * constants.options.z;
    return pow(value / (1.0f + value), 1.0f / 2.2f);
}

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    const uint2 pixel = dispatch_id.xy;
    if (pixel.x >= width || pixel.y >= height)
        return;

    const uint mode = uint(constants.options.x);
    const bool fixed_slice = constants.options.y >= 0.0f;
    const float2 uv = (float2(pixel) + 0.5f) / float2(width, height);
    uint nx, ny, nz;
    injected_volume.GetDimensions(nx, ny, nz);
    const uint3 dims = uint3(nx, ny, nz);
    const FroxelRay ray = make_froxel_ray(constants.camera, uv);
    float depth = ray.far_depth;
    uint slice = uint(max(0.0f, constants.options.y));
    if (!fixed_slice)
    {
        if (ray.far_depth <= ray.near_depth)
        {
            const float clear = mode == TRANSMITTANCE ? 1.0f : 0.0f;
            output_image[pixel] = float4(clear.xxx, 1.0f);
            return;
        }
        const float z = depth_image.Load(int3(pixel, 0));
        if (z < 1.0f)
        {
            const float3 world = reconstruct_world_position(constants.camera.inverse_view_projection, uv, z);
            depth = camera_space_depth(constants.camera.position.xyz, constants.camera.forward.xyz, world);
        }
        slice = uint(saturate(froxel_depth_fraction(constants.camera, ray, depth)) * float(nz));
    }
    const uint3 cell = min(uint3(uint2(uv * float2(nx, ny)), slice), dims - 1u);
    const int4 address = int4(cell, 0);
    float3 color;
    if (mode == INTEGRATED || mode == TRANSMITTANCE)
    {
        float4 value;
        if (fixed_slice)
            value = integrated_volume.Load(address);
        else
            value = sample_froxel_boundary_volume(integrated_volume, volume_sampler, uv, constants.camera,
                                                  ray, depth, float4(0.0f, 0.0f, 0.0f, 1.0f));
        color = mode == TRANSMITTANCE ? saturate(value.aaa) : preview(value.rgb);
    }
    else if (mode == EXTINCTION)
    {
        const float extinction = injected_volume.Load(address).a;
        color = saturate(extinction / max(constants.options.w, 1e-8f)).xxx;
    }
    else if (mode == FILTERED)
    {
        const float3 strength = saturate(constants.filtering.x) * saturate(constants.filtering.yzw);
        color = preview(sample_texture_3d_binomial(resolved_volume, volume_sampler, cell, dims, strength).rgb);
    }
    else if (mode == INJECTED)
        color = preview(injected_volume.Load(address).rgb);
    else if (mode == TEMPORAL)
        color = preview(resolved_volume.Load(address).rgb);
    else if (mode == DIFFERENCE)
        color = preview(abs(float3(resolved_volume.Load(address).rgb) - float3(injected_volume.Load(address).rgb)));
    else
        color = 0.0f;

    output_image[pixel] = float4(color, 1.0f);
}
