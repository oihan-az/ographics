#include "color/srgb.hlsli"

struct ViewConstants
{
    uint mode;
    float compensation;
    float split;
    float gray;
    float minimum;
    float maximum;
    float2 padding;
};

[[vk::push_constant]] ConstantBuffer<ViewConstants> settings;
[[vk::binding(0, 0)]] [[vk::image_format("rgba8")]] RWTexture2D<unorm float4> output_image;
[[vk::binding(1, 0)]] Texture2D<half4> hdr_image;
[[vk::binding(2, 0)]] Texture2D<half4> mapped_image;
[[vk::binding(3, 0)]] StructuredBuffer<float> exposure_buffer;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    if (id.x >= width || id.y >= height)
        return;

    float3 mapped = mapped_image.Load(int3(id.xy, 0)).rgb;
    float3 color = mapped;
    if (settings.mode == 2)
    {
        if ((id.x + 0.5f) < settings.split * width)
        {
            float3 hdr = hdr_image.Load(int3(id.xy, 0)).rgb;
            color = linear_to_srgb(hdr * exposure_buffer[0] * settings.compensation);
        }
    }
    else
    {
        bool red, blue;
        if (settings.mode == 1)
        {
            float3 hdr = max(float3(hdr_image.Load(int3(id.xy, 0)).rgb), 0.0f);
            float luminance = dot(hdr, float3(0.2126f, 0.7152f, 0.0722f));
            red = luminance * settings.minimum > settings.gray;
            blue = luminance * settings.maximum < settings.gray;
        }
        else
        {
            red = any(mapped >= 1.0f);
            blue = any(mapped <= 0.0f);
        }
        float gray = dot(mapped, float3(0.2126f, 0.7152f, 0.0722f));
        color = red || blue ? float3(red ? 1.f : 0.f, 0.08f, blue ? 1.f : 0.f) : gray.xxx;
    }
    output_image[id.xy] = float4(color, 1.f);
}
