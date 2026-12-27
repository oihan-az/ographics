struct ShadowDrawConstants
{
    float4x4 model;
    float4x4 light_view_projection;
};

[[vk::push_constant]] ConstantBuffer<ShadowDrawConstants> constants;

struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
};

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;

    const float4 world_position = mul(constants.model, float4(input.position, 1.0f));

    output.position = mul(constants.light_view_projection, world_position);
    output.uv = input.uv;

    return output;
}
