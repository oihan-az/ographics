#include "post_processing/dithering/dithering.hlsli"

struct ViewConstants
{
    uint mode;
    uint gradient;
    float split;
};

[[vk::push_constant]] ConstantBuffer<ViewConstants> settings;
[[vk::binding(0, 0)]] [[vk::image_format("rgba8")]] RWTexture2D<unorm float4> output_image;
[[vk::binding(1, 0)]] Texture2D<half4> input_image;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    if (id.x >= width || id.y >= height)
        return;

    float2 pixel = float2(id.xy);
    if (settings.mode == 1u)
    {
        float noise = interleaved_gradient_noise(pixel);
        output_image[id.xy] = float4(noise.xxx, 1.0f);
        return;
    }

    float3 source = saturate(input_image.Load(int3(id.xy, 0)).rgb);
    if (settings.gradient != 0u)
    {
        float ramp = lerp(24.0f, 40.0f, pixel.x / max(float(width) - 1.0f, 1.0f)) / 255.0f;
        source = ramp.xxx;
    }

    bool use_noise = pixel.y + 0.5f >= settings.split * height;
    float3 result = use_noise ? dither_8bit(source, pixel) : source;
    output_image[id.xy] = float4(result, 1.0f);
}
