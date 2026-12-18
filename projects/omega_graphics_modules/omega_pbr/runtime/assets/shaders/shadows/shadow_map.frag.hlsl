#include "../materials/alpha_mask.hlsli"

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

struct ShadowAlphaConstants
{
    [[vk::offset(128)]] float alpha_factor;
    float alpha_cutoff;
    uint flags;
    uint padding;
};

[[vk::push_constant]] ConstantBuffer<ShadowAlphaConstants> constants;

[[vk::binding(0, 0)]] Texture2D<float4> base_color_texture;
[[vk::binding(1, 0)]] SamplerState material_sampler;

static const uint ALPHA_MASK_ENABLED = 1u << 0;
static const uint HAS_BASE_COLOR = 1u << 1;

void PSMain(PSInput input)
{
    if ((constants.flags & ALPHA_MASK_ENABLED) == 0)
        return;

    float alpha = constants.alpha_factor;

    if ((constants.flags & HAS_BASE_COLOR) != 0)
        alpha *= base_color_texture.Sample(material_sampler, input.uv).a;

    apply_alpha_mask(alpha, constants.alpha_cutoff);
}