#ifndef OMEGA_TRANSFORM_HLSLI
#define OMEGA_TRANSFORM_HLSLI

float4 transform_position(float4x4 transform, float3 position)
{
    return mul(transform, float4(position, 1.0f));
}

float3 transform_direction(float4x4 transform, float3 direction)
{
    return mul((float3x3) transform, direction);
}

float4 project_position(float4x4 view_projection, float4 world_position)
{
    return mul(view_projection, world_position);
}

float3x3 inverse_transpose(float3x3 m)
{
    const float3 a = m[0];
    const float3 b = m[1];
    const float3 c = m[2];

    const float3 r0 = cross(b, c);
    const float3 r1 = cross(c, a);
    const float3 r2 = cross(a, b);

    const float determinant = dot(a, r0);

    return float3x3(r0, r1, r2) / determinant;
}

float3 transform_normal(float4x4 transform, float3 normal)
{
    const float3x3 normal_matrix = inverse_transpose((float3x3) transform);
    return normalize(mul(normal_matrix, normal));
}

#endif