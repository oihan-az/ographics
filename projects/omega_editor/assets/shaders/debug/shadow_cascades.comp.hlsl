#include "camera/projection.hlsli"
#include "shadows/shadow_cascade.hlsli"

struct CascadeConstants
{
    float4x4 inverse_view_projection;
    float4 camera_position;
    float4 camera_forward;
    uint light_index;
    uint padding1;
    uint padding2;
    uint padding3;
};

[[vk::push_constant]]
ConstantBuffer<CascadeConstants> constants;

[[vk::binding(0, 0)]]
Texture2D<float> depth_image;
[[vk::binding(1, 0)]]
[[vk::image_format("rgba8")]]
RWTexture2D<unorm float4> output_image;

[[vk::binding(0, 1)]]
StructuredBuffer<AtlasShadowHeader> directional_shadow_data;
[[vk::binding(3, 1)]]
StructuredBuffer<ShadowLookup> directional_shadow_lookup;
[[vk::binding(8, 1)]]
StructuredBuffer<AtlasShadowView> shadow_views;

float3 cascade_color(uint index)
{
    const float3 colors[8] = {
        float3(0.90f, 0.24f, 0.22f), float3(0.25f, 0.85f, 0.38f),
        float3(0.24f, 0.48f, 0.95f), float3(0.95f, 0.82f, 0.25f),
        float3(0.78f, 0.33f, 0.90f), float3(0.22f, 0.82f, 0.84f),
        float3(0.96f, 0.48f, 0.18f), float3(0.76f, 0.80f, 0.88f)
    };
    return colors[index % 8u];
}

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    if (dispatch_id.x >= width || dispatch_id.y >= height)
        return;

    const uint2 pixel = dispatch_id.xy;
    const float depth = depth_image.Load(int3(pixel, 0));
    float3 color = float3(0.30f, 0.30f, 0.30f);
    if (depth >= 1.0f)
    {
        output_image[pixel] = float4(0.09f, 0.10f, 0.12f, 1.0f);
        return;
    }

    if (constants.light_index != INVALID_SHADOW_INDEX)
    {
        const ShadowLookup lookup = directional_shadow_lookup[constants.light_index];
        if (has_shadow(lookup))
        {
            const AtlasShadowHeader shadow = directional_shadow_data[lookup.data_index];
            const float2 uv = (float2(pixel) + 0.5f) / float2(width, height);
            const float3 position = reconstruct_world_position(constants.inverse_view_projection, uv, depth);
            const float camera_depth = camera_space_depth(constants.camera_position.xyz,
                                                          constants.camera_forward.xyz, position);
            const ShadowCascadeSelection selection = select_shadow_cascade(shadow, shadow_views, camera_depth);
            if (selection.primary != INVALID_SHADOW_INDEX)
            {
                const uint first = shadow.view_range.x;
                const AtlasShadowView primary = shadow_views[first + selection.primary];
                if (primary.indices.x != INVALID_SHADOW_INDEX)
                    color = cascade_color(selection.primary);
                if (selection.secondary != INVALID_SHADOW_INDEX)
                {
                    const AtlasShadowView secondary = shadow_views[first + selection.secondary];
                    const float3 next = secondary.indices.x == INVALID_SHADOW_INDEX
                                            ? float3(0.30f, 0.30f, 0.30f) : cascade_color(selection.secondary);
                    color = lerp(color, next, selection.blend);
                }
            }
        }
    }
    output_image[pixel] = float4(color, 1.0f);
}
