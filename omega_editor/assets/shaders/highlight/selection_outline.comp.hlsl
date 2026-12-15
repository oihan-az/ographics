struct OutlineConstants
{
    float4 color;
    float4 viewport_params;
};

[[vk::push_constant]]
ConstantBuffer<OutlineConstants> constants;

[[vk::binding(0, 0)]]
Texture2D<float> selection_mask;

[[vk::binding(1, 0)]]
[[vk::image_format("rgba8")]]
RWTexture2D<unorm float4> scene_color;

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width;
    uint height;

    scene_color.GetDimensions(width, height);

    if (dispatch_id.x >= width || dispatch_id.y >= height)
        return;

    const int2 pixel = int2(dispatch_id.xy);

    // Do not modify the interior of selected meshes

    const float center =
        selection_mask.Load(int3(pixel, 0));

    if (center > 0.5f)
        return;

    const float2 image_size = float2(width, height);

    const float2 viewport_size = max(constants.viewport_params.xy, 1.0f);

    const float thickness = max(constants.viewport_params.z, 0.0f);

    // Convert source-image offsets into
    // displayed viewport pixels

    const float2 pixel_scale = viewport_size / image_size;

    // Include a half-pixel antialiasing region

    const float radius = thickness + 0.5f;

    // Bound the search cost for extremely small viewports

    const int2 search_radius = min(int2(ceil(radius / pixel_scale)), int2(16, 16));

    float nearest_distance_squared = radius * radius;

    bool found = false;

    // Search neighboring mask pixels

    for (int y = -search_radius.y; y <= search_radius.y; ++y)
    {
        for (int x = -search_radius.x; x <= search_radius.x; ++x)
        {
            const int2 offset = int2(x, y);

            const float2 displayed_offset = float2(offset) * pixel_scale;

            const float distance_squared = dot(displayed_offset, displayed_offset);

            if (distance_squared >= nearest_distance_squared)
                continue;

            const int2 sample_pixel = pixel + offset;

            // Avoid sampling outside the mask

            if (any(sample_pixel < int2(0, 0)) ||
                sample_pixel.x >= int(width) ||
                sample_pixel.y >= int(height))
            {
                continue;
            }

            const float mask = selection_mask.Load(int3(sample_pixel, 0));

            if (mask > 0.5f)
            {
                nearest_distance_squared = distance_squared;

                found = true;
            }
        }
    }

    if (!found)
        return;

    const float distance = sqrt(nearest_distance_squared);

    // Smooth the outer edge

    const float coverage = saturate(thickness + 0.5f - distance);
    const float opacity = constants.color.a * coverage;
    const float4 original = scene_color[pixel];
    const float3 result = lerp(original.rgb, constants.color.rgb, opacity);

    scene_color[pixel] = float4(result, original.a);
}