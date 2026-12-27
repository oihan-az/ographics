#ifndef OMEGA_HISTORY_RECTIFICATION_HLSLI
#define OMEGA_HISTORY_RECTIFICATION_HLSLI

float3 history_uncertainty(
    float3 mean,
    float3 standard_deviation,
    float absolute_floor,
    float relative_floor)
{
    return max(standard_deviation, absolute_floor + relative_floor * abs(mean));
}

float3 clip_history_variance(
    float3 history,
    float3 mean,
    float3 uncertainty,
    float gamma)
{
    const float3 radius = gamma * uncertainty;
    return clamp(history, mean - radius, mean + radius);
}

#endif // OMEGA_HISTORY_RECTIFICATION_HLSLI