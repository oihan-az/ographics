#ifndef OMEGA_SPOT_LIGHT_HLSLI
#define OMEGA_SPOT_LIGHT_HLSLI

#include "lights/light_sample.hlsli"
#include "lights/light_attenuation.hlsli"

struct SpotLight
{
    // XYZ position, W range
    float4 position_range;

    // XYZ direction
    float4 direction;

    // RGB color, W intensity
    float4 color_intensity;

    // X outer cone cosine, Y inner cone cosine
    float4 outer_inner_cos;
};

float spot_light_cone_attenuation(SpotLight light, float3 light_to_surface)
{
    const float theta = dot(normalize(light.direction.xyz), light_to_surface);
    const float outer_cos = light.outer_inner_cos.x;
    const float inner_cos = light.outer_inner_cos.y;
    return saturate((theta - outer_cos) / max(inner_cos - outer_cos, 0.0001f));
}

LightSample sample_spot_light(SpotLight light, float3 position, 
    float regularization_radius_squared = 0.0f,
    float cone_attenuation_override = -1.0f)
{
    LightSample sample;
    sample.direction = float3(0.0f, 0.0f, 1.0f);
    sample.radiance = 0.0f;

    float3 to_light = light.position_range.xyz - position;
    float distance_to_light = length(to_light);

    if (distance_to_light >= light.position_range.w ||
        distance_to_light <= 0.0001f)
    {
        return sample;
    }

    sample.direction = to_light / distance_to_light;

    float3 light_to_surface = -sample.direction;

    const float cone = cone_attenuation_override >= 0.0f ?
                       cone_attenuation_override :
                       spot_light_cone_attenuation(light, -sample.direction);

    float attenuation = punctual_light_attenuation(
        distance_to_light,
        light.position_range.w,
        regularization_radius_squared
    );

    sample.radiance = light.color_intensity.rgb * light.color_intensity.w * attenuation * cone;

    return sample;
}

#endif // OMEGA_SPOT_LIGHT_HLSLI