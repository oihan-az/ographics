#ifndef OMEGA_TEXTURE_COORDINATES_HLSLI
#define OMEGA_TEXTURE_COORDINATES_HLSLI

float2 texture_sample_uv(uint2 coordinate, uint2 dimensions, float2 offset)
{
    return (float2(coordinate) + saturate(offset)) / float2(dimensions);
}

float2 texture_sample_uv(uint2 coordinate, uint2 dimensions)
{
    return texture_sample_uv(coordinate, dimensions, float2(0.5f, 0.5f));
}

#endif // OMEGA_TEXTURE_COORDINATES_HLSLI
