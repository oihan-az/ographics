#ifndef OMEGA_DASH_PATTERN_HLSLI
#define OMEGA_DASH_PATTERN_HLSLI

float dash_coverage(
    float coordinate,
    float dash_length,
    float gap_length)
{
    if (dash_length <= 0.0f)
        return 0.0f;

    if (gap_length <= 0.0f)
        return 1.0f;

    const float period = dash_length + gap_length;
    const float phase = frac(coordinate / period + 0.5f) * period - period * 0.5f;
    const float distance = abs(phase) - dash_length * 0.5f;

    // Antialias the beginning and end of each dash
    return saturate(0.5f - distance);
}

float dash_coordinate(float2 position, float2 direction)
{
    return abs(direction.x) >= abs(direction.y)
        ? position.x
        : position.y;
}

#endif