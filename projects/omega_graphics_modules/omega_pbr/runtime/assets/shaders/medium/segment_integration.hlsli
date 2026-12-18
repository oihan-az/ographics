#ifndef OMEGA_SEGMENT_INTEGRATION_HLSLI
#define OMEGA_SEGMENT_INTEGRATION_HLSLI

float volumetric_transmittance(float extinction, float distance)
{
    return exp(-extinction * distance);
}

float3 integrate_scattering(float3 scattering, float extinction, float distance)
{
    const float optical_depth = extinction * distance;

    // Taylor expansion avoids cancellation and division by zero.
    if (optical_depth < 1e-3f)
    {
        return scattering * distance *
               (1.0f - optical_depth * 0.5f + optical_depth * optical_depth / 6.0f);
    }

    const float transmittance = volumetric_transmittance(extinction, distance);
    return scattering * (1.0f - transmittance) / extinction;
}

float4 integrate_volumetric_segment(float4 accumulated, float4 scattering_extinction, float distance)
{
    const float3 scattering = scattering_extinction.rgb;
    const float extinction = max(scattering_extinction.a, 0.0f);
    const float transmittance = volumetric_transmittance(extinction, distance);
    const float3 integrated_scattering = integrate_scattering(scattering, extinction, distance);

    accumulated.rgb += accumulated.a * integrated_scattering;
    accumulated.a *= transmittance;
    return accumulated;
}

#endif // OMEGA_SEGMENT_INTEGRATION_HLSLI
