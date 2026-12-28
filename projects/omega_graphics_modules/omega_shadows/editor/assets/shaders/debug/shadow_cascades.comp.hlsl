#include "camera/projection.hlsli"
#include "shadows/shadow_cascade.hlsli"
#include "shadows/point_shadow.hlsli"
#include "lights/point_light.hlsli"

struct CascadeConstants
{
    float4x4 inverse_view_projection;
    float4 camera_position;
    float4 camera_forward;
    uint light_index;
    uint kind;
    uint mode;
    uint slice;
    float gain;
    uint linear_depth;
    uint page_count;
    uint page;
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

[[vk::binding(1, 1)]] StructuredBuffer<AtlasShadowHeader> spot_data;
[[vk::binding(2, 1)]] StructuredBuffer<AtlasShadowHeader> point_data;
[[vk::binding(4, 1)]] StructuredBuffer<ShadowLookup> spot_lookup;
[[vk::binding(5, 1)]] StructuredBuffer<ShadowLookup> point_lookup;
[[vk::binding(0, 2)]] Texture2D<float> pages[];
[[vk::binding(1, 3)]] StructuredBuffer<PointLight> point_lights;

static const float3 missing = float3(0.30f, 0.30f, 0.30f);
static const float3 background = float3(0.09f, 0.10f, 0.12f);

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

bool get_header(out AtlasShadowHeader header)
{
    header = (AtlasShadowHeader)0;
    const uint i = constants.light_index;
    if (i == INVALID_SHADOW_INDEX)
        return false;
    if (constants.kind == 0u)
    {
        const ShadowLookup link = directional_shadow_lookup[i];
        if (!has_shadow(link)) return false;
        header = directional_shadow_data[link.data_index];
    }
    else if (constants.kind == 1u)
    {
        const ShadowLookup link = point_lookup[i];
        if (!has_shadow(link)) return false;
        header = point_data[link.data_index];
    }
    else
    {
        const ShadowLookup link = spot_lookup[i];
        if (!has_shadow(link)) return false;
        header = spot_data[link.data_index];
    }
    return atlas_shadow_valid(header);
}

bool valid_tile(AtlasShadowView v)
{
    return v.indices.x < constants.page_count && v.distances.w > 0.0f && all(v.atlas_uv.zw > 0.0f);
}

float3 tile_depth(AtlasShadowView v, float2 uv)
{
    const uint page = v.indices.x;
    const uint2 size = uint2(round(v.distances.w / v.atlas_uv.zw));
    const uint2 pixel = uint2(atlas_clamp_uv(v, uv) * float2(size));
    float z = pages[NonUniformResourceIndex(page)].Load(int3(pixel, 0));
    if (constants.linear_depth != 0u && constants.kind != 0u && z < 1.0f)
    {
        const float n = v.projection_parameters.x;
        const float f = v.projection_parameters.y;
        z = (shadow_linear_depth(z, n, f, true) - n) / max(f - n, 1e-6f);
    }
    return saturate((1.0f - z) * constants.gain).xxx;
}

float3 inspect_map(AtlasShadowHeader header, float2 pixel, float2 size)
{
    const float side = min(size.x, size.y);
    const float2 uv = (pixel - 0.5f * (size - side)) / side;
    if (any(uv < 0.0f) || any(uv >= 1.0f))
        return background;

    const uint first = header.view_range.x;
    const uint slice = min(constants.slice, header.view_range.y - 1u);
    const AtlasShadowView chosen = shadow_views[first + slice];
    if (!valid_tile(chosen)) return missing;
    if (constants.mode == 3u) return tile_depth(chosen, uv);

    // Empty atlas regions are not cleared. Only inspect live views of this light.
    for (uint i = 0u; i < header.view_range.y; ++i)
    {
        const AtlasShadowView v = shadow_views[first + i];
        if (v.indices.x != chosen.indices.x || !valid_tile(v)) continue;
        const float2 offset = uv - v.atlas_uv.xy;
        if (any(offset < 0.0f) || any(offset >= v.atlas_uv.zw)) continue;
        const float2 edge = min(offset, v.atlas_uv.zw - offset) * side;
        if (min(edge.x, edge.y) < 1.5f)
            return i == slice ? float3(1.0f, 0.72f, 0.15f) : float3(0.33f, 0.60f, 0.75f);
        return tile_depth(v, offset / v.atlas_uv.zw);
    }
    return background;
}

float3 inspect_receiver(AtlasShadowHeader header, uint2 pixel, uint2 size)
{
    const float depth = depth_image.Load(int3(pixel, 0));
    if (depth >= 1.0f) return background;
    const float2 uv = (float2(pixel) + 0.5f) / float2(size);
    const float3 world = reconstruct_world_position(constants.inverse_view_projection, uv, depth);
    const uint first = header.view_range.x;
    uint slice = 0u;
    if (constants.kind == 0u)
    {
        const float distance_to_camera = camera_space_depth(constants.camera_position.xyz,
                                                            constants.camera_forward.xyz, world);
        const ShadowCascadeSelection sel = select_shadow_cascade(header, shadow_views, distance_to_camera);
        if (sel.primary == INVALID_SHADOW_INDEX) return missing;
        slice = sel.primary;
        if (constants.mode == 1u)
        {
            if (!valid_tile(shadow_views[first + slice])) return missing;
            float3 color = cascade_color(slice);
            if (sel.secondary != INVALID_SHADOW_INDEX)
            {
                if (!valid_tile(shadow_views[first + sel.secondary])) return missing;
                color = lerp(color, cascade_color(sel.secondary), sel.blend);
            }
            return color;
        }
    }
    else if (constants.kind == 1u)
    {
        const float4 source = point_lights[constants.light_index].position_range;
        const float3 delta = world - source.xyz;
        if (length(delta) >= source.w || dot(delta, delta) < 1e-10f) return missing;
        slice = point_shadow_face(delta);
    }
    if (slice >= header.view_range.y) return missing;
    const AtlasShadowView v = shadow_views[first + slice];
    if (!valid_tile(v)) return missing;
    float2 local;
    float z;
    if (!atlas_project(v, world, local, z)) return missing;
    return float3(local, 0.0f);
}

// A tile dispatch owns a half-open rectangle. Rounding shared edges identically
// avoids overlapping writes at non-integer viewport scales.
void draw_page_tile(uint2 id, uint2 size)
{
    AtlasShadowHeader header;
    if (!get_header(header)) return;
    if (constants.slice >= header.view_range.y) return;
    const AtlasShadowView v = shadow_views[header.view_range.x + constants.slice];
    if (!valid_tile(v) || v.indices.x != constants.page) return;
    const uint side = min(size.x, size.y);
    const uint2 origin = (size - side) / 2u;
    const uint2 start = uint2(round(v.atlas_uv.xy * float(side)));
    const uint2 stop = uint2(round((v.atlas_uv.xy + v.atlas_uv.zw) * float(side)));
    if (any(start + id >= stop)) return;
    const uint2 extent = stop - start;
    const float2 uv = (float2(id) + 0.5f) / float2(extent);
    float3 color = tile_depth(v, uv);
    if (any(id == 0u) || any(id + 1u == extent))
    {
        const float3 borders[3] = { float3(0.25f, 0.60f, 1.0f), float3(1.0f, 0.70f, 0.18f),
                                    float3(0.25f, 0.88f, 0.48f) };
        color = borders[constants.kind];
    }
    output_image[origin + start + id] = float4(color, 1.0f);
}

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint2 size;
    output_image.GetDimensions(size.x, size.y);
    const uint2 pixel = dispatch_id.xy;
    if (any(pixel >= size)) return;
    if (constants.mode == 5u)
    {
        output_image[pixel] = float4(background, 1.0f);
        return;
    }
    if (constants.mode == 6u)
    {
        draw_page_tile(pixel, size);
        return;
    }
    AtlasShadowHeader header;
    float3 color = missing;
    if (get_header(header))
    {
        if (constants.mode >= 3u)
            color = inspect_map(header, float2(pixel) + 0.5f, float2(size));
        else
            color = inspect_receiver(header, pixel, size);
    }
    output_image[pixel] = float4(color, 1.0f);
}
