#include "../math/dash_pattern.hlsli"

struct OutlineConstants
{
    float4 color;
    float4 viewport_params;
    float4 dash_params;

    uint depth_mode;
    uint3 padding;
};

[[vk::push_constant]]
ConstantBuffer<OutlineConstants> constants;

[[vk::binding(0, 0)]]
Texture2D<float2> selection_mask;

[[vk::binding(1, 0)]]
[[vk::image_format("rgba8")]]
RWTexture2D<unorm float4> scene_color;

static const uint DEPTH_MODE_VISIBLE = 0u;
static const uint DEPTH_MODE_XRAY = 1u;
static const uint DEPTH_MODE_ALWAYS = 2u;

bool belongs_to_selection(float2 mask)
{
    if (constants.depth_mode == DEPTH_MODE_VISIBLE)
        return mask.r > 0.5f;

    return mask.g > 0.5f;
}

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width;
    uint height;

    scene_color.GetDimensions(width, height);

    if (dispatch_id.x >= width ||
        dispatch_id.y >= height)
    {
        return;
    }

    const int2 pixel = int2(dispatch_id.xy);

    const float2 center = selection_mask.Load(int3(pixel, 0));

    // Generate exterior outlines only

    if (belongs_to_selection(center))
        return;

    const float2 image_size = float2(width, height);

    const float2 viewport_size = max(constants.viewport_params.xy, 1.0f);

    const float thickness = max(constants.viewport_params.z, 0.0f);

    const float occluded_opacity = saturate(constants.viewport_params.w);

    const float2 pixel_scale = viewport_size / image_size;

    // Include the antialiasing region

    const float radius = thickness + 0.5f;

    const float radius_squared = radius * radius;

    const int2 search_radius = min(int2(ceil(radius / pixel_scale)), int2(16, 16));

    float nearest_distance_squared = radius_squared;

    bool nearest_visible = false;
    bool found = false;
    float2 nearest_offset = float2(0.0f, 0.0f);  
    
    // Find the nearest selected pixel

    for (int y = -search_radius.y; y <= search_radius.y; ++y)
    {
        for (int x = -search_radius.x; x <= search_radius.x; ++x)
        {
            const int2 offset = int2(x, y);

            const float2 displayed_offset = float2(offset) * pixel_scale;

            const float distance_squared = dot(displayed_offset, displayed_offset);

            if (distance_squared >= radius_squared ||
                distance_squared > nearest_distance_squared)
            {
                continue;
            }

            const int2 sample_pixel = pixel + offset;

            if (any(sample_pixel < int2(0, 0)) ||
                sample_pixel.x >= int(width) ||
                sample_pixel.y >= int(height))
            {
                continue;
            }

            const float2 mask = selection_mask.Load(int3(sample_pixel, 0));

            if (!belongs_to_selection(mask))
                continue;

            const bool visible = mask.r > 0.5f;

            // Prefer a visible sample when two
            // samples have the same distance

            if (!found ||
                distance_squared < nearest_distance_squared ||
                (distance_squared == nearest_distance_squared &&
                 visible && !nearest_visible))
            {
                nearest_distance_squared = distance_squared;
            
                nearest_visible = visible;
            
                nearest_offset = displayed_offset;
            
                found = true;
            }
        }
    }

    if (!found)
        return;

    const float distance = sqrt(nearest_distance_squared);

    float coverage = saturate(thickness + 0.5f - distance);

    float visibility = 1.0f;

    const bool occluded = constants.depth_mode == DEPTH_MODE_XRAY && !nearest_visible;

    if (occluded)
    {
        visibility = occluded_opacity;

        if (constants.dash_params.z > 0.5f)
        {
            // Estimate the tangent of the silhouette

            const float2 tangent = float2(-nearest_offset.y, nearest_offset.x);

            // Convert the source pixel to displayed pixels

            const float2 screen_position = (float2(pixel) + 0.5f) * pixel_scale;
            const float coordinate = dash_coordinate(screen_position, tangent);
            coverage *= dash_coverage(coordinate, constants.dash_params.x, constants.dash_params.y);
        }
    }

    const float opacity = constants.color.a * coverage * visibility;

    const float4 original = scene_color[pixel];

    const float3 result = lerp(original.rgb, constants.color.rgb, opacity);

    scene_color[pixel] = float4(result, original.a);
}