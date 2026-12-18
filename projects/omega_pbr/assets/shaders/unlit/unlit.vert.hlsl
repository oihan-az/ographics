#include "../math/transform.hlsli"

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
    output.position = project_position(constants.view_projection, transform_position(constants.model, input.position));
    return output;
}
