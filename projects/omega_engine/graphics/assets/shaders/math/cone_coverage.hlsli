#ifndef OMEGA_CONE_COVERAGE_HLSLI
#define OMEGA_CONE_COVERAGE_HLSLI

#include "math/circle.hlsli"
#include "math/gauss_legendre.hlsli"

static const float CONE_COSINE_EPSILON = 1e-4f;
static const float UNIT_SPHERE_VOLUME = 4.0f * CIRCLE_PI / 3.0f;

// Assumes a forward cone with a half-angle below 90 degrees.
float cone_half_angle_tangent(float cone_cos)
{
    return sqrt(max(1.0f - cone_cos * cone_cos, 0.0f)) / max(cone_cos, CONE_COSINE_EPSILON);
}

float cone_section_intersection_area(float footprint_radius, float radial_distance, float axial_depth, float cone_cos)
{
    if (cone_cos >= 1.0f)
        return 0.0f;

    const float cone_radius = axial_depth * cone_half_angle_tangent(cone_cos);
    return circle_intersection_area(footprint_radius, cone_radius, radial_distance);
}

// Estimate the mean linear-cosine cone attenuation over a unit sphere.
// Axial and radial distances are expressed in units of the sphere radius.
float sphere_cone_coverage(float axial_distance, float radial_distance, float outer_cos, float inner_cos,
                           uint axial_samples, uint angular_samples)
{
    const float near_depth = max(axial_distance - 1.0f, 0.0f);
    const float far_depth = axial_distance + 1.0f;
    if (far_depth <= near_depth)
        return 0.0f;

    axial_samples = gauss_legendre_order(axial_samples);
    angular_samples = gauss_legendre_order(angular_samples);

    const float cosine_range = max(inner_cos - outer_cos, CONE_COSINE_EPSILON);
    const float center_depth = (near_depth + far_depth) * 0.5f;
    const float half_depth = (far_depth - near_depth) * 0.5f;

    float integrated_area = 0.0f;

    [loop]
    for (uint i = 0u; i < axial_samples; ++i)
    {
        const float2 axial = gauss_legendre_sample(axial_samples, i);
        const float axial_depth = center_depth + half_depth * axial.x;
        const float offset = axial_depth - axial_distance;
        const float footprint_radius = sqrt(max(1.0f - offset * offset, 0.0f));

        float area = 0.0f;

        [loop]
        for (uint j = 0u; j < angular_samples; ++j)
        {
            const float2 angular = gauss_legendre_sample(angular_samples, j);
            const float threshold = angular.x * 0.5f + 0.5f;
            const float cone_cos = outer_cos + cosine_range * threshold;
            const float section = cone_section_intersection_area(footprint_radius, radial_distance, axial_depth, cone_cos);
            area += section * (angular.y * 0.5f);
        }

        integrated_area += area * axial.y;
    }

    return saturate(integrated_area * half_depth / UNIT_SPHERE_VOLUME);
}

#endif // OMEGA_CONE_COVERAGE_HLSLI
