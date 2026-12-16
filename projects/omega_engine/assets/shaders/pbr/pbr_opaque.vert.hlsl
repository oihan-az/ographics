#include "../math/transform.hlsli"

struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
};

struct VSOutput
{
    precise float4 position : SV_Position;

    float2 uv : TEXCOORD0;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 world_position : POSITION1;
};

struct VertexConstants
{
    float4x4 model;
    float4x4 view_projection;
};

[[vk::push_constant]]
ConstantBuffer<VertexConstants> constants;

VSOutput VSMain(VSInput input)
{
    VSOutput output;

    const float4 world_position = transform_position(constants.model, input.position);

    output.position = project_position(constants.view_projection, world_position);

    output.world_position = world_position.xyz;
    output.uv = input.uv;

    output.normal = transform_normal(constants.model, input.normal);

    output.tangent = normalize(transform_direction(constants.model, input.tangent));

    return output;
}