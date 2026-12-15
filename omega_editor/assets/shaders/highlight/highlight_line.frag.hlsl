#include "../math/dash_pattern.hlsli"

struct HighlightConstants
{
    float4x4 view_projection;
    float4 viewport_params;
    float4 dash_params;
};

[[vk::push_constant]]
ConstantBuffer<HighlightConstants> constants;

struct PSInput
{
    float4 position : SV_Position;

    [[vk::location(0)]]
    float4 color : COLOR0;

    [[vk::location(1)]]
    noperspective float edge_distance : TEXCOORD0;

    [[vk::location(2)]]
    noperspective float dash_position : TEXCOORD1;
};

float4 PSMain(PSInput input) : SV_Target0
{
    const float half_width = max(constants.viewport_params.z, 1.0f) * 0.5f;

    float coverage = saturate(half_width + 0.5f - abs(input.edge_distance));

    // Apply the dash pattern only when enabled

    if (constants.dash_params.z > 0.5f)
    {
        coverage *= dash_coverage(input.dash_position, constants.dash_params.x, constants.dash_params.y);
    }

    const float opacity = saturate(constants.viewport_params.w);

    return float4(input.color.rgb, input.color.a * coverage * opacity);
}