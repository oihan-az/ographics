#ifndef OMEGA_SAMPLING_GEOMETRY_HLSLI
#define OMEGA_SAMPLING_GEOMETRY_HLSLI

static const float UNIFORM_INTERVAL_VARIANCE = 1.0f / 12.0f;
static const float UNIFORM_SPHERE_RMS_TO_RADIUS = 1.2909944487f;

// Squared diagonal = sum of squared side lengths of a rectangular box.
float uniform_box_rms_radius(float diagonal_squared)
{
    return sqrt(diagonal_squared * UNIFORM_INTERVAL_VARIANCE);
}

float uniform_sphere_radius_from_rms(float rms_radius)
{
    return rms_radius * UNIFORM_SPHERE_RMS_TO_RADIUS;
}

#endif // OMEGA_SAMPLING_GEOMETRY_HLSLI
