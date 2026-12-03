#ifndef OMEGA_PHASE_FUNCTION_HLSLI
#define OMEGA_PHASE_FUNCTION_HLSLI

static const float PHASE_PI = 3.14159265359f;

float phase_isotropic()
{
    return 1.0f / (4.0f * PHASE_PI);
}

float phase_henyey_greenstein(float cos_theta, float anisotropy)
{
    const float g = clamp(anisotropy, -0.99f, 0.99f);
    cos_theta = clamp(cos_theta, -1.0f, 1.0f);

    const float g2 = g * g;
    const float denominator = max(1.0f + g2 - 2.0f * g * cos_theta, 1e-6f);
    return (1.0f - g2) / (4.0f * PHASE_PI * denominator * sqrt(denominator));
}

#endif // OMEGA_PHASE_FUNCTION_HLSLI
