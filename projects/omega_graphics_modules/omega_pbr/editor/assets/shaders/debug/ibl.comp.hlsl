#include "pbr/ibl.hlsli"

struct ViewConstants
{
    float4 center_mode;
    float4 horizontal_exposure;
    float4 vertical_roughness;
    float4 options; // sphere, LUT channel, last mip, reserved
};

[[vk::push_constant]] ConstantBuffer<ViewConstants> view;
[[vk::binding(0, 0)]] [[vk::image_format("rgba8")]] RWTexture2D<unorm float4> output_image;
[[vk::binding(1, 0)]] TextureCube<half4> irradiance;
[[vk::binding(2, 0)]] TextureCube<half4> prefiltered;
[[vk::binding(3, 0)]] Texture2D<half2> lut;
[[vk::binding(4, 0)]] SamplerState linear_clamp;

[numthreads(8, 8, 1)]
void CSMain(uint3 id : SV_DispatchThreadID)
{
    uint2 size;
    output_image.GetDimensions(size.x, size.y);
    if (any(id.xy >= size))
        return;

    float2 ndc = 2.0f * (float2(id.xy) + 0.5f) / float2(size) - 1.0f;
    float2 square = ndc * float2(size) / float(min(size.x, size.y));
    uint mode = uint(view.center_mode.w);
    if (mode == 3)
    {
        float2 uv = 0.5f + 0.5f * square;
        float2 ab = environment_brdf(uv.x, uv.y, lut, linear_clamp);
        float value = view.options.y == 0 ? ab.x : ab.y;
        output_image[id.xy] = float4(all(abs(square) <= 1) ? value.xxx : float3(0.08f, 0.08f, 0.08f), 1);
        return;
    }

    float3 center = view.center_mode.xyz;
    float3 horizontal = view.horizontal_exposure.xyz;
    float3 vertical = view.vertical_roughness.xyz;
    float roughness = view.vertical_roughness.w;
    float3 color;
    if (view.options.x == 0)
    {
        float3 ray = normalize(center + ndc.x * horizontal + ndc.y * vertical);
        color = mode == 1 ? irradiance.SampleLevel(linear_clamp, ray, 0).rgb
                          : prefiltered.SampleLevel(linear_clamp, ray, roughness * view.options.z).rgb;
    }
    else
    {
        float2 p = square / 0.86f;
        float r2 = dot(p, p);
        if (r2 >= 1)
        {
            output_image[id.xy] = float4(0.08f, 0.08f, 0.08f, 1);
            return;
        }

        PbrSurface surface = (PbrSurface)0;
        surface.view_direction = -normalize(center);
        surface.normal = normalize(p.x * normalize(horizontal) + p.y * normalize(vertical)
                                   + sqrt(1 - r2) * surface.view_direction);
        surface.base_color = 1.0f;
        surface.metallic = mode == 1 ? 0.0f : 1.0f;
        surface.roughness = mode == 1 ? 1.0f : roughness;
        color = mode == 1 ? evaluate_diffuse_ibl(surface, irradiance, linear_clamp)
                          : evaluate_specular_ibl(surface, prefiltered, linear_clamp, lut, linear_clamp);
    }

    float3 exposed = max(0.0f, color * view.horizontal_exposure.w);
    output_image[id.xy] = float4(pow(exposed / (1.0f + exposed), 1.0f / 2.2f), 1);
}
