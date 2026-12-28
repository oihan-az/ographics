struct Options { float4 values; };
[[vk::push_constant]] ConstantBuffer<Options> options;
[[vk::binding(0, 0)]] [[vk::image_format("rgba8")]] RWTexture2D<unorm float4> output_image;
[[vk::binding(1, 0)]] Texture2D<float4> capture_image;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint2 size, src;
    output_image.GetDimensions(size.x, size.y);
    if (any(id.xy >= size))
        return;
    capture_image.GetDimensions(src.x, src.y);
    uint2 pixel = min(uint2((float2(id.xy) + 0.5f) * float2(src) / float2(size)), src - 1u);
    float3 c = max(capture_image.Load(int3(pixel, 0)).rgb, 0.0f);
    if (options.values.y > 0.5f)
    {
        c = min(c, 65504.0f) * options.values.x;
        c = pow(c / (1.0f + c), 1.0f / 2.2f);
    }
    else if (options.values.z > 0.5f)
    {
        float3 high = 1.055f * pow(c, 1.0f / 2.4f) - 0.055f;
        c = lerp(12.92f * c, high, step(0.0031308f, c));
    }
    output_image[id.xy] = float4(saturate(c), 1.0f);
}
