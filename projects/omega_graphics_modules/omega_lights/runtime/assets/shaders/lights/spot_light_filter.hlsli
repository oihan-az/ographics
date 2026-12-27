#ifndef OMEGA_SPOT_LIGHT_FILTER_HLSLI
#define OMEGA_SPOT_LIGHT_FILTER_HLSLI

#include "lights/spot_light.hlsli"
#include "math/cone_coverage.hlsli"

static const float SPOT_FILTER_EPSILON = 1e-4f;

struct SpotConeFilterSettings
{
    float start;
    float end;
    uint axial_samples;
    uint angular_samples;
};

float spot_cone_filter_weight(float relative_cone_radius, SpotConeFilterSettings settings)
{
    return 1.0f - smoothstep(settings.start, settings.end, relative_cone_radius);
}

// A negative result requests ordinary point-sampled angular attenuation.
// The footprint is a sphere centered on an unjittered sample position.
float spot_light_cone_override(SpotLight light, float3 world_position, float3 center_position,
                               float footprint_radius, SpotConeFilterSettings settings)
{
    if (footprint_radius <= SPOT_FILTER_EPSILON)
        return -1.0f;

    const float outer_cos = light.outer_inner_cos.x;
    const float inner_cos = light.outer_inner_cos.y;
    if (outer_cos <= SPOT_FILTER_EPSILON || outer_cos >= 1.0f)
        return -1.0f;

    const float3 direction = normalize(light.direction.xyz);
    const float3 offset = (center_position - light.position_range.xyz) / footprint_radius;
    const float axial_distance = dot(offset, direction);
    const float outer_tangent = cone_half_angle_tangent(outer_cos);

    const float relative_cone_radius = max(axial_distance, 0.0f) * outer_tangent;
    const float filter_weight = spot_cone_filter_weight(relative_cone_radius, settings);
    if (filter_weight <= 0.0f)
        return -1.0f;

    const float3 radial_offset = offset - direction * axial_distance;
    const float radial_distance = length(radial_offset);
    const float far_depth = axial_distance + 1.0f;

    float filtered_cone = 0.0f;
    if (far_depth > 0.0f && radial_distance < far_depth * outer_tangent + 1.0f)
    {
        filtered_cone = sphere_cone_coverage(axial_distance, radial_distance, outer_cos, inner_cos,
                                           settings.axial_samples, settings.angular_samples);
    }

    if (filter_weight >= 1.0f)
        return filtered_cone;

    const float3 light_to_sample = world_position - light.position_range.xyz;
    const float3 sample_direction = light_to_sample * rsqrt(max(dot(light_to_sample, light_to_sample), 1e-8f));
    const float sampled_cone = spot_light_cone_attenuation(light, sample_direction);

    return lerp(sampled_cone, filtered_cone, filter_weight);
}

#endif // OMEGA_SPOT_LIGHT_FILTER_HLSLI
