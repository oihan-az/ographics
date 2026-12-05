#ifndef OMEGA_TEXTURE_3D_STATISTICS_HLSLI
#define OMEGA_TEXTURE_3D_STATISTICS_HLSLI

#include "../math/sample_statistics.hlsli"

SampleStatistics3 sample_texture_3d_axial_rgb_statistics(
    Texture3D<half4> volume,
    uint3 coordinate,
    uint3 dimensions,
    float3 center_sample)
{
    SampleStatistics3 statistics = (SampleStatistics3) 0;

    add_sample(statistics, center_sample);

    const int3 center = int3(coordinate);
    const int3 size = int3(dimensions);

    const int3 offsets[6] =
    {
        int3(-1, 0, 0),
        int3(1, 0, 0),
        int3(0, -1, 0),
        int3(0, 1, 0),
        int3(0, 0, -1),
        int3(0, 0, 1)
    };

    [unroll]
    for (uint i = 0u; i < 6u; ++i)
    {
        const int3 neighbor = center + offsets[i];

        if (all(neighbor >= 0) && all(neighbor < size))
        {
            const float3 rgb = float3(volume.Load(int4(neighbor, 0)).rgb);

            add_sample(statistics, rgb);
        }
    }

    return statistics;
}

#endif // OMEGA_TEXTURE_3D_STATISTICS_HLSLI