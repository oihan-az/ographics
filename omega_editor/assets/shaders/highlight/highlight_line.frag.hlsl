struct HighlightConstants
{
    float4x4 view_projection;
    float4 viewport_params;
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
};

float4 PSMain(PSInput input) : SV_Target0
{
    const float half_width = max(constants.viewport_params.z, 1.0f) * 0.5f;

    const float coverage = saturate(half_width + 0.5f - abs(input.edge_distance));

    return float4(input.color.rgb, input.color.a * coverage);
}