#ifndef OMEGA_EXPONENTIAL_DISTRIBUTION_HLSLI
#define OMEGA_EXPONENTIAL_DISTRIBUTION_HLSLI

static const float EXPONENTIAL_DISTRIBUTION_EPSILON = 1e-3f;

// Normalized exponential mapping on [0, 1], with a linear limit at zero.
float exponential_distribution(float fraction, float strength)
{
    fraction = saturate(fraction);
    if (strength < EXPONENTIAL_DISTRIBUTION_EPSILON)
        return fraction;

    return (exp(strength * fraction) - 1.0f) / (exp(strength) - 1.0f);
}

float inverse_exponential_distribution(float fraction, float strength)
{
    fraction = saturate(fraction);
    if (strength < EXPONENTIAL_DISTRIBUTION_EPSILON)
        return fraction;

    return saturate(log(1.0f + fraction * (exp(strength) - 1.0f)) / strength);
}

#endif // OMEGA_EXPONENTIAL_DISTRIBUTION_HLSLI
