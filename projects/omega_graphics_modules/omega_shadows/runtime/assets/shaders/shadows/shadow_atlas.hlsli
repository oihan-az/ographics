#ifndef OMEGA_SHADOW_ATLAS_HLSLI
#define OMEGA_SHADOW_ATLAS_HLSLI

#include "shadows/shadow_filter.hlsli"
#include "shadows/shadow_lookup.hlsli"

struct AtlasShadowHeader
{
    uint4 view_range;     // x = first view record, y = number of views
    float4 parameters;    // x = depth bias, y = normal bias
    ShadowFilter filter;
};

struct AtlasShadowView
{
    float4x4 view_projection;
    float4 atlas_uv;              // xy = normalized origin; zw = normalized tile size
    float4 distances;             // xyz = cascade range; w = physical tile resolution
    float4 projection_parameters; // x near, y far, z local UV scale
    uint4 indices;                // x page descriptor, y light type, z cascade/face
};

bool atlas_shadow_valid(AtlasShadowHeader header)
{
    return header.view_range.x != INVALID_SHADOW_INDEX && header.view_range.y != 0u;
}

float2 atlas_clamp_uv(AtlasShadowView view, float2 local_uv)
{
    const float2 texel_uv = view.atlas_uv.zw / max(view.distances.w, 1.0f);
    const float2 minimum = view.atlas_uv.xy + texel_uv * 0.5f;
    const float2 maximum = view.atlas_uv.xy + view.atlas_uv.zw - texel_uv * 0.5f;
    return clamp(view.atlas_uv.xy + local_uv * view.atlas_uv.zw, minimum, maximum);
}

bool atlas_project(
    AtlasShadowView view,
    float3 world_position,
    out float2 local_uv,
    out float reference_depth)
{
    const float4 clip = mul(view.view_projection, float4(world_position, 1.0f));
    local_uv = 0.0f;
    reference_depth = 1.0f;

    if (clip.w <= 0.0f)
        return false;

    const float3 ndc = clip.xyz / clip.w;
    local_uv = ndc.xy * 0.5f + 0.5f;
    reference_depth = ndc.z;

    return all(local_uv >= 0.0f) && all(local_uv <= 1.0f) && reference_depth >= 0.0f && reference_depth <= 1.0f;
}

#endif // OMEGA_SHADOW_ATLAS_HLSLI
