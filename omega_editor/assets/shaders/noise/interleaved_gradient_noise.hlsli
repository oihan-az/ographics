#ifndef OMEGA_INTERLEAVED_GRADIENT_NOISE_HLSLI
#define OMEGA_INTERLEAVED_GRADIENT_NOISE_HLSLI

static const float IGN_SCALE = 52.9829189f;
static const float2 IGN_GRADIENT = float2(0.06711056f, 0.00583715f);

// Spatial offset between consecutive depth slices
static const float IGN_SLICE_OFFSET = 5.588238f;

// Heuristic spatial offsets for channel decorrelation
static const float3 IGN_CHANNEL_OFFSET_Y = float3(19.0f, 47.0f, 13.0f);
static const float3 IGN_CHANNEL_OFFSET_Z = float3(73.0f, 29.0f, 31.0f);

// Two-dimensional interleaved gradient noise
float interleaved_gradient_noise(float2 position)
{
    return frac(IGN_SCALE * frac(dot(position, IGN_GRADIENT)));
}

// Three-dimensional extension using shifted XY slices
float interleaved_gradient_noise(float3 position)
{
    const float2 offset = float2(1.0f, 1.0f) * position.z * IGN_SLICE_OFFSET;
    return interleaved_gradient_noise(position.xy + offset);
}

// Three-component interleaved gradient noise using permuted coordinates and spatial offsets
float3 interleaved_gradient_noise_3d(float3 position)
{
    return float3(
        interleaved_gradient_noise(position.xyz),
        interleaved_gradient_noise(position.yzx + IGN_CHANNEL_OFFSET_Y),
        interleaved_gradient_noise(position.zxy + IGN_CHANNEL_OFFSET_Z)
    );
}

#endif // OMEGA_INTERLEAVED_GRADIENT_NOISE_HLSLI