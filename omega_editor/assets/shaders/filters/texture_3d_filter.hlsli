#ifndef OMEGA_TEXTURE_3D_FILTER_HLSLI
#define OMEGA_TEXTURE_3D_FILTER_HLSLI

static const float BINOMIAL_FILTER_RADIUS = 0.5f;
static const float BINOMIAL_FILTER_WEIGHT = 1.0f / 8.0f;

// Three-tap separable kernel evaluated by eight trilinear samples.
// Requires linear filtering and clamp-to-edge addressing for edge replication.
float4 sample_texture_3d_binomial(Texture3D<half4> volume, SamplerState volume_sampler,
                                  uint3 coordinate, uint3 dimensions, float3 strength)
{
    strength = saturate(strength);
    if (all(strength <= 0.0f))
        return volume.Load(int4(coordinate, 0));

    const float3 texel_size = rcp(float3(dimensions));
    const float3 uvw = (float3(coordinate) + 0.5f) * texel_size;
    const float3 radius = texel_size * BINOMIAL_FILTER_RADIUS * strength;

    float4 result = 0.0f;

    [unroll]
    for (int z = -1; z <= 1; z += 2)
    {
        [unroll]
        for (int y = -1; y <= 1; y += 2)
        {
            [unroll]
            for (int x = -1; x <= 1; x += 2)
            {
                const float3 offset = float3(x, y, z) * radius;
                result += volume.SampleLevel(volume_sampler, uvw + offset, 0.0f);
            }
        }
    }

    return result * BINOMIAL_FILTER_WEIGHT;
}

#endif // OMEGA_TEXTURE_3D_FILTER_HLSLI
