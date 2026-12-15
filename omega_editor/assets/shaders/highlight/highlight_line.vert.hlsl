struct HighlightConstants
{
    float4x4 view_projection;
    float4 viewport_params;
};

[[vk::push_constant]]
ConstantBuffer<HighlightConstants> constants;

struct VSInput
{
    [[vk::location(0)]]
    float3 start_position : POSITION0;

    [[vk::location(1)]]
    float4 start_color : COLOR0;

    [[vk::location(2)]]
    float3 end_position : POSITION1;

    [[vk::location(3)]]
    float4 end_color : COLOR1;
};

struct VSOutput
{
    float4 position : SV_Position;

    [[vk::location(0)]]
    float4 color : COLOR0;

    [[vk::location(1)]]
    noperspective float edge_distance : TEXCOORD0;
};

// Each clip plane defines an interval in which
// the line segment remains visible.
bool clip_plane(
    float start_distance,
    float end_distance,
    inout float t_min,
    inout float t_max)
{
    if (start_distance < 0.0f &&
        end_distance < 0.0f)
    {
        return false;
    }

    if (start_distance < 0.0f ||
        end_distance < 0.0f)
    {
        const float t =
            start_distance /
            (start_distance - end_distance);

        if (start_distance < 0.0f)
            t_min = max(t_min, t);
        else
            t_max = min(t_max, t);
    }

    return t_min <= t_max;
}

bool clip_segment(
    float4 a,
    float4 b,
    float2 padding,
    out float t_min,
    out float t_max)
{
    t_min = 0.0f;
    t_max = 1.0f;

    // Vulkan zero-to-one clip depth.

    if (!clip_plane(a.z, b.z, t_min, t_max))
        return false;

    if (!clip_plane(
            a.w - a.z,
            b.w - b.z,
            t_min,
            t_max))
    {
        return false;
    }

    // Avoid perspective division near w = 0.

    if (!clip_plane(
            a.w - 0.00001f,
            b.w - 0.00001f,
            t_min,
            t_max))
    {
        return false;
    }

    // Expanded lateral clip planes preserve lines
    // that partially overlap the viewport edges.

    const float x_limit = 1.0f + padding.x;
    const float y_limit = 1.0f + padding.y;

    if (!clip_plane(
            x_limit * a.w + a.x,
            x_limit * b.w + b.x,
            t_min,
            t_max))
        return false;

    if (!clip_plane(
            x_limit * a.w - a.x,
            x_limit * b.w - b.x,
            t_min,
            t_max))
        return false;

    if (!clip_plane(
            y_limit * a.w + a.y,
            y_limit * b.w + b.y,
            t_min,
            t_max))
        return false;

    if (!clip_plane(
            y_limit * a.w - a.y,
            y_limit * b.w - b.y,
            t_min,
            t_max))
        return false;

    return true;
}

VSOutput VSMain(
    VSInput input,
    uint vertex_id : SV_VertexID)
{
    VSOutput output;

    // Default to a degenerate triangle.
    output.position = float4(0.0f, 0.0f, 0.0f, 1.0f);
    output.color = 0.0f;
    output.edge_distance = 0.0f;

    const float2 viewport_size =
        max(constants.viewport_params.xy, 1.0f);

    const float thickness =
        max(constants.viewport_params.z, 1.0f);

    const float half_width = thickness * 0.5f;

    // Additional geometry for the antialiasing region.
    const float extent = half_width + 0.5f;

    const float4 original_a = mul(
        constants.view_projection,
        float4(input.start_position, 1.0f));

    const float4 original_b = mul(
        constants.view_projection,
        float4(input.end_position, 1.0f));

    float t_min;
    float t_max;

    if (!clip_segment(
            original_a,
            original_b,
            2.0f * extent / viewport_size,
            t_min,
            t_max))
    {
        return output;
    }

    const float4 a =
        lerp(original_a, original_b, t_min);

    const float4 b =
        lerp(original_a, original_b, t_max);

    // Perspective division.

    const float2 ndc_a = a.xy / a.w;
    const float2 ndc_b = b.xy / b.w;

    // Calculate direction in displayed pixel space.

    const float2 delta =
        (ndc_b - ndc_a) * viewport_size * 0.5f;

    const float length_squared = dot(delta, delta);

    if (length_squared < 0.000001f)
        return output;

    const float2 direction =
        delta * rsqrt(length_squared);

    const float2 perpendicular =
        float2(-direction.y, direction.x);

    // Two triangles forming the line quad.
    //
    // X: endpoint
    // Y: side

    static const float2 corners[6] =
    {
        float2(0.0f, -1.0f),
        float2(1.0f, -1.0f),
        float2(1.0f, 1.0f),

        float2(0.0f, -1.0f),
        float2(1.0f, 1.0f),
        float2(0.0f, 1.0f)
    };

    const float2 corner = corners[vertex_id];

    float4 clip_position = lerp(a, b, corner.x);

    const float2 offset_pixels = perpendicular * corner.y * extent;

    const float2 offset_ndc = offset_pixels * 2.0f / viewport_size;

    // Convert the NDC offset back to clip space

    clip_position.xy += offset_ndc * clip_position.w;

    output.position = clip_position;

    output.color = lerp(input.start_color, input.end_color, lerp(t_min, t_max, corner.x));

    output.edge_distance = corner.y * extent;

    return output;
}