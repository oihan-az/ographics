#ifndef OMEGA_CIRCLE_HLSLI
#define OMEGA_CIRCLE_HLSLI

static const float CIRCLE_PI = 3.14159265359f;

// Area shared by two circles separated by a given distance
float circle_intersection_area(float radius_a, float radius_b, float distance)
{
    if (radius_a <= 0.0f || radius_b <= 0.0f)
        return 0.0f;

    // Disjoint circles
    if (distance >= radius_a + radius_b)
        return 0.0f;

    // One circle is completely contained within the other
    if (distance <= abs(radius_a - radius_b))
    {
        const float radius = min(radius_a, radius_b);
        return CIRCLE_PI * radius * radius;
    }

    // Partially intersecting circles.
    const float a2 = radius_a * radius_a;
    const float b2 = radius_b * radius_b;
    const float d2 = distance * distance;

    const float angle_a = acos(clamp((d2 + a2 - b2) / (2.0f * distance * radius_a), -1.0f, 1.0f));
    const float angle_b = acos(clamp((d2 + b2 - a2) / (2.0f * distance * radius_b), -1.0f, 1.0f));

    const float determinant = (-distance + radius_a + radius_b) *
                              (distance + radius_a - radius_b) *
                              (distance - radius_a + radius_b) *
                              (distance + radius_a + radius_b);

    return a2 * angle_a + b2 * angle_b - 0.5f * sqrt(max(determinant, 0.0f));
}

#endif // OMEGA_CIRCLE_HLSLI