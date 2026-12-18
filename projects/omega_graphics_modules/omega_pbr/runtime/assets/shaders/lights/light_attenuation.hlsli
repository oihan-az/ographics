#ifndef OMEGA_LIGHT_ATTENUATION_HLSLI
#define OMEGA_LIGHT_ATTENUATION_HLSLI

static const float LIGHT_ATTENUATION_EPSILON = 0.0001f;

// Regularized inverse-square distance attenuation
float light_distance_attenuation(float distance_squared, float regularization_radius_squared = 0.0f)
{
    return rcp(max(distance_squared + regularization_radius_squared, LIGHT_ATTENUATION_EPSILON));
}

// Smooth attenuation towards the light range
float light_range_attenuation(float distance_to_light, float range)
{
    const float range_ratio = distance_to_light / range;
    const float range_fade = saturate(1.0f - range_ratio * range_ratio);
    return range_fade * range_fade;
}

// Combined distance and range attenuation
float punctual_light_attenuation(float distance_to_light, float range, float regularization_radius_squared = 0.0f)
{
    const float distance_squared = distance_to_light * distance_to_light;

    return light_distance_attenuation(distance_squared, regularization_radius_squared) *
           light_range_attenuation(distance_to_light, range);
}

#endif // OMEGA_LIGHT_ATTENUATION_HLSLI