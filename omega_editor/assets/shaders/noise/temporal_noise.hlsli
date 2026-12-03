#ifndef OMEGA_TEMPORAL_NOISE_HLSLI
#define OMEGA_TEMPORAL_NOISE_HLSLI

// Generalized golden ratios: phi^(d + 1) = phi + 1
static const float GOLDEN_RATIO_1D = 1.618033988749895f;
static const float GOLDEN_RATIO_2D = 1.324717957244746f;
static const float GOLDEN_RATIO_3D = 1.220744084605759f;

// Low-discrepancy additive recurrence sequences
static const float TEMPORAL_SEQUENCE_1D = 1.0f / GOLDEN_RATIO_1D;

static const float2 TEMPORAL_SEQUENCE_2D = float2(
    1.0f / GOLDEN_RATIO_2D,
    1.0f / (GOLDEN_RATIO_2D * GOLDEN_RATIO_2D)
);

static const float3 TEMPORAL_SEQUENCE_3D = float3(
    1.0f / GOLDEN_RATIO_3D,
    1.0f / (GOLDEN_RATIO_3D * GOLDEN_RATIO_3D),
    1.0f / (GOLDEN_RATIO_3D * GOLDEN_RATIO_3D * GOLDEN_RATIO_3D)
);

static const uint TEMPORAL_NOISE_PERIOD = 256u;

float temporal_noise(float noise, uint frame_index)
{
    const uint frame = frame_index % TEMPORAL_NOISE_PERIOD;
    return frac(noise + float(frame) * TEMPORAL_SEQUENCE_1D);
}

float2 temporal_noise(float2 noise, uint frame_index)
{
    const uint frame = frame_index % TEMPORAL_NOISE_PERIOD;
    return frac(noise + float(frame) * TEMPORAL_SEQUENCE_2D);
}

float3 temporal_noise(float3 noise, uint frame_index)
{
    const uint frame = frame_index % TEMPORAL_NOISE_PERIOD;
    return frac(noise + float(frame) * TEMPORAL_SEQUENCE_3D);
}

#endif // OMEGA_TEMPORAL_NOISE_HLSLI