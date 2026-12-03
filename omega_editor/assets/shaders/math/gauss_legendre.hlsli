#ifndef OMEGA_GAUSS_LEGENDRE_HLSLI
#define OMEGA_GAUSS_LEGENDRE_HLSLI

static const uint GAUSS_LEGENDRE_MIN_ORDER = 1u;
static const uint GAUSS_LEGENDRE_MAX_ORDER = 5u;

// Packed (node, weight) rules on [-1, 1], in ascending order.
static const float2 GAUSS_LEGENDRE_RULES[15] =
{
    float2(0.0f, 2.0f),
    float2(-0.5773502692f, 1.0f),
    float2(0.5773502692f, 1.0f),
    float2(-0.7745966692f, 0.5555555556f),
    float2(0.0f, 0.8888888889f),
    float2(0.7745966692f, 0.5555555556f),
    float2(-0.8611363116f, 0.3478548451f),
    float2(-0.3399810436f, 0.6521451549f),
    float2(0.3399810436f, 0.6521451549f),
    float2(0.8611363116f, 0.3478548451f),
    float2(-0.9061798459f, 0.2369268851f),
    float2(-0.5384693101f, 0.4786286705f),
    float2(0.0f, 0.5688888889f),
    float2(0.5384693101f, 0.4786286705f),
    float2(0.9061798459f, 0.2369268851f)
};

uint gauss_legendre_order(uint order)
{
    return clamp(order, GAUSS_LEGENDRE_MIN_ORDER, GAUSS_LEGENDRE_MAX_ORDER);
}

// The caller clamps order and ensures index < order.
float2 gauss_legendre_sample(uint order, uint index)
{
    return GAUSS_LEGENDRE_RULES[order * (order - 1u) / 2u + index];
}

#endif // OMEGA_GAUSS_LEGENDRE_HLSLI
