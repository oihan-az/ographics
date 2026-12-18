#ifndef OMEGA_UNLIT_MATERIAL_HLSLI
#define OMEGA_UNLIT_MATERIAL_HLSLI

#include "../color/srgb.hlsli"

struct MaterialConstants
{
    [[vk::offset(128)]] float4 base_color;
    uint alpha_mask;
    float alpha_cutoff;
    uint padding1;
    uint padding2;
};

[[vk::push_constant]]
ConstantBuffer<MaterialConstants> constants;

float4 unlit_color(float4 color)
{
    if (constants.alpha_mask != 0u)
        clip(color.a - constants.alpha_cutoff);
    return float4(linear_to_srgb(color.rgb), 1.0f);
}

#endif
