#include "environment_map/atmosphere_view.hlsli"

[[vk::binding(0, 0)]]
[[vk::image_format("rgba8")]]
RWTexture2D<unorm float4> output_image;

static const uint RAYLEIGH = 1;
static const uint MIE = 2;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint2 size;
    output_image.GetDimensions(size.x, size.y);
    if (any(id.xy >= size))
        return;

    float2 ndc = 2.0f * (float2(id.xy) + 0.5f) / float2(size) - 1.0f;
    AtmosphereIntegral sky = integrate_sky_view(ndc);

    uint mode = uint(view.origin.w);
    float3 color = sky.transmittance;
    if (mode == RAYLEIGH || mode == MIE)
    {
        float3 source = mode == RAYLEIGH ? sky.rayleigh : sky.mie;
        float3 exposed = max(0.0f, source * view.incident_light.xyz);
        color = pow(exposed / (1.0f + exposed), 1.0f / 2.2f);
    }

    output_image[id.xy] = float4(saturate(color), 1.0f);
}
