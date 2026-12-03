#ifndef OMEGA_DITHERING_HLSLI
#define OMEGA_DITHERING_HLSLI

#include "../../noise/interleaved_gradient_noise.hlsli"

float3 dither_8bit(float3 color, float2 pixel_position)
{
    const float noise = interleaved_gradient_noise(pixel_position) - 0.5f;
    return saturate(color + noise / 255.0f);
}

#endif // OMEGA_DITHERING_HLSLI
