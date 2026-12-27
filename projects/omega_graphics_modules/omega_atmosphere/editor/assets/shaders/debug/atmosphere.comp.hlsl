#include "environment_map/atmosphere.hlsli"

struct ViewConstants
{
    AtmosphereMedium medium;
    float4 origin_mode;
    float4 sun_direction;
    float4 incident_light;
    float4 horizontal;
    float4 vertical;
};

[[vk::push_constant]]
ConstantBuffer<ViewConstants> view;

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
    float3 center = float3(view.sun_direction.w, view.horizontal.w, view.vertical.w);
    float3 ray = normalize(center + ndc.x * view.horizontal.xyz + ndc.y * view.vertical.xyz);
    AtmosphereIntegral sky = integrate_atmosphere(view.medium, view.origin_mode.xyz, ray,
                                                  normalize(view.sun_direction.xyz));

    uint mode = uint(view.origin_mode.w);
    float3 color = sky.transmittance;
    if (mode == RAYLEIGH || mode == MIE)
    {
        float3 source = mode == RAYLEIGH ? sky.rayleigh : sky.mie;
        float3 exposed = max(0.0f, source * view.incident_light.xyz);
        color = pow(exposed / (1.0f + exposed), 1.0f / 2.2f);
    }

    output_image[id.xy] = float4(saturate(color), 1.0f);
}
