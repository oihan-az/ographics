struct VSInput
{
    [[vk::location(0)]] float3 position : POSITION;
};

struct DrawConstants
{
    float4x4 model;
    float4x4 view_projection;
};

[[vk::push_constant]]
ConstantBuffer<DrawConstants> constants;

struct VSOutput
{
    precise float4 position : SV_Position;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;
    const float4 world_position = mul(constants.model, float4(input.position, 1.0f));
    output.position = mul(constants.view_projection, world_position);
    return output;
}
