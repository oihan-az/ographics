#include "environment_map/atmosphere_view.hlsli"

[[vk::binding(0, 0)]]
Texture2D<float> scene_depth;

[[vk::binding(1, 0)]]
[[vk::image_format("rgba16f")]]
RWTexture2D<float4> output_image;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint2 size;
    output_image.GetDimensions(size.x, size.y);
    if (any(id.xy >= size))
        return;

    // The G-buffer clears depth to 1. Leave every shaded surface untouched.
    if (scene_depth.Load(int3(id.xy, 0)) != 1.0f)
        return;

    float2 ndc = 2.0f * (float2(id.xy) + 0.5f) / float2(size) - 1.0f;
    AtmosphereIntegral sky = integrate_sky_view(ndc);
    output_image[id.xy] = float4((sky.rayleigh + sky.mie) * view.incident_light.rgb, 1.0f);
}
