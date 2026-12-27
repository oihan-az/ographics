#ifndef OMEGA_STRATIFIED_TEMPORAL_NOISE_HLSLI
#define OMEGA_STRATIFIED_TEMPORAL_NOISE_HLSLI

#include "noise/temporal_noise.hlsli"

static const uint TEMPORAL_OCTANT_COUNT = 8u;
static const uint TEMPORAL_OCTANT_BLOCK_COUNT = TEMPORAL_NOISE_PERIOD / TEMPORAL_OCTANT_COUNT;

// Octant visitation order optimized for short rolling sample windows
static const uint TEMPORAL_OCTANT_ORDER[TEMPORAL_OCTANT_COUNT] =
{
    0u, 7u, 1u, 2u, 4u, 3u, 6u, 5u
};

// Decode an octant index into its three binary coordinates
uint3 temporal_octant_coordinate(uint octant)
{
    return uint3(octant & 1u, (octant >> 1u) & 1u, (octant >> 2u) & 1u);
}

// Stratified temporal noise with progressive sampling inside each octant
float3 stratified_temporal_noise(float3 noise, uint frame_index)
{
    const uint frame = frame_index % TEMPORAL_NOISE_PERIOD;
    const uint block = frame / TEMPORAL_OCTANT_COUNT;
    const uint octant = TEMPORAL_OCTANT_ORDER[frame % TEMPORAL_OCTANT_COUNT];

    // Spatially decorrelate the octant visitation order
    const uint3 spatial_mask = uint3(noise * 2.0f);
    const uint3 coordinate = temporal_octant_coordinate(octant) ^ spatial_mask;

    // Generate an independent phase offset for each octant
    const uint local_index = block + octant * TEMPORAL_OCTANT_BLOCK_COUNT;
    const float3 local_noise = temporal_noise(frac(noise * 2.0f), local_index);
    return (float3(coordinate) + local_noise) * 0.5f;
}

#endif // OMEGA_STRATIFIED_TEMPORAL_NOISE_HLSLI