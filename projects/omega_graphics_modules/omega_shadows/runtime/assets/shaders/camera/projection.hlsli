#ifndef OMEGA_PROJECTION_HLSLI
#define OMEGA_PROJECTION_HLSLI

float2 uv_to_ndc(float2 uv)
{
    return uv * 2.0f - 1.0f;
}

float2 ndc_to_uv(float2 ndc)
{
    return ndc * 0.5f + 0.5f;
}

float3 reconstruct_world_position(float4x4 inverse_view_projection, float2 uv, float depth)
{
    const float4 world = mul(inverse_view_projection, float4(uv_to_ndc(uv), depth, 1.0f));
    return world.xyz / world.w;
}

float camera_space_depth(float3 camera_position, float3 camera_forward, float3 world_position)
{
    return dot(world_position - camera_position, camera_forward);
}

// Standard zero-to-one clip depth. Reject positions behind the camera
bool project_world_position(float4x4 view_projection, float3 world_position, out float3 ndc)
{
    ndc = 0.0f;
    const float4 clip = mul(view_projection, float4(world_position, 1.0f));
    if (clip.w <= 1e-6f)
        return false;

    ndc = clip.xyz / clip.w;
    return true;
}

#endif // OMEGA_PROJECTION_HLSLI
