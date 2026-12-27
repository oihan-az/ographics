#include "../geometry/ray_sphere.hlsli"

struct AtmosphereMedium
{
    float4 planet;
    float4 scattering;
    float4 settings;
};

struct AtmosphereIntegral
{
    float3 rayleigh;
    float3 mie;
    float3 transmittance;
};

static const float PI = 3.14159265359f;

// Returns Rayleigh and Mie density relative to sea level
float2 atmosphere_density(AtmosphereMedium medium, float3 position)
{
    float altitude = max(length(position) - medium.planet.x, 0.0f);

    float rayleigh_density = exp(-altitude / medium.planet.z);
    float mie_density = exp(-altitude / medium.planet.w);
    return float2(rayleigh_density, mie_density);
}

// Optical depth from a point toward the sun
float2 sun_optical_depth(AtmosphereMedium medium, float3 position, float3 sun_direction)
{
    float t_near, t_far;

    if (!intersect_sphere(
        position,
        sun_direction,
        medium.planet.y,
        t_near,
        t_far))
    {
        return float2(0.0f, 0.0f);
    }

    uint SUN_SAMPLES = uint(medium.settings.z);
    float step_size = t_far / float(SUN_SAMPLES);
    float2 optical_depth = 0.0f;

    for (uint i = 0; i < SUN_SAMPLES; ++i)
    {
        float distance = (float(i) + 0.5f) * step_size;
        float3 sample_position = position + sun_direction * distance;
        optical_depth += atmosphere_density(medium, sample_position) * step_size;
    }

    return optical_depth;
}

float rayleigh_phase(float cos_theta)
{
    return 3.0f / (16.0f * PI) * (1.0f + cos_theta * cos_theta);
}

float mie_phase(float cos_theta, float g)
{
    float g2 = g * g;
    float denominator = max(1.0f + g2 - 2.0f * g * cos_theta, 1e-4f);
    return (1.0f - g2) / (4.0f * PI * denominator * sqrt(denominator));
}

// Scattering is per unit incident radiance. An empty path transmits all light.
AtmosphereIntegral integrate_atmosphere(AtmosphereMedium medium, float3 origin, float3 direction,
                                        float3 sun_direction)
{
    AtmosphereIntegral result;
    result.rayleigh = 0.0f;
    result.mie = 0.0f;
    result.transmittance = 1.0f;

    float atmosphere_near, atmosphere_far;
    if (!intersect_sphere(
        origin,
        direction,
        medium.planet.y,
        atmosphere_near,
        atmosphere_far))
    {
        return result;
    }

    float start_distance = max(atmosphere_near, 0.0f);
    float end_distance = atmosphere_far;

    // Stop the view ray when it hits the planet
    float ground_near, ground_far;
    if (intersect_sphere(
        origin,
        direction,
        medium.planet.x,
        ground_near,
        ground_far))
    {
        if (ground_far > 0.0f)
            end_distance = min(end_distance, max(ground_near, 0.0f));
    }

    if (end_distance <= start_distance)
        return result;

    float3 beta_rayleigh = medium.scattering.xyz;
    float beta_mie = medium.scattering.w;

    float mu = dot(direction, sun_direction);

    float phase_rayleigh = rayleigh_phase(mu);
    float phase_mie = mie_phase(mu, medium.settings.x);

    uint VIEW_SAMPLES = uint(medium.settings.y);
    float step_size = (end_distance - start_distance) / float(VIEW_SAMPLES);

    float2 view_depth = 0.0f;

    for (uint i = 0; i < VIEW_SAMPLES; ++i)
    {
        float distance = start_distance + (float(i) + 0.5f) * step_size;
        float3 position = origin + direction * distance;
        float2 density = atmosphere_density(medium, position);
        view_depth += density * step_size;

        // The planet may obstruct the sun
        float ground_t_near, ground_t_far;
        if (intersect_sphere(
            position,
            sun_direction,
            medium.planet.x,
            ground_t_near,
            ground_t_far))
        {
            if (ground_t_far > 0.0f && ground_t_near >= 0.0f)
                continue;
        }

        float2 sun_depth = sun_optical_depth(medium, position, sun_direction);
        float2 total_depth = view_depth + sun_depth;
        float3 extinction = exp(-(beta_rayleigh * total_depth.x + beta_mie * total_depth.y));
        // Both scattering terms share the same extinction on both ray segments.
        float3 weight = extinction * step_size;
        result.rayleigh += weight * density.x;
        result.mie += weight * density.y;
    }

    result.rayleigh *= beta_rayleigh * phase_rayleigh;
    result.mie *= beta_mie * phase_mie;
    result.transmittance = exp(-(beta_rayleigh * view_depth.x + beta_mie * view_depth.y));
    return result;
}
