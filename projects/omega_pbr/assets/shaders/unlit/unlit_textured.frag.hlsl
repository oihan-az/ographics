#include "unlit_material.hlsli"

[[vk::binding(0, 0)]] Texture2D<float4> base_color_texture;
[[vk::binding(1, 0)]] SamplerState material_sampler;

struct PSInput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float2 uv : TEXCOORD0;
};

float4 PSMain(PSInput input) : SV_Target0
{
    return unlit_color(constants.base_color * base_color_texture.Sample(material_sampler, input.uv));
}
