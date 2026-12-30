#include "environment_map/atmosphere.hlsli"

struct AtmosphereView
{
    AtmosphereMedium medium;
    float4 origin;
    float4 sun_direction;
    float4 incident_light;
    float4 horizontal;
    float4 vertical;
};

[[vk::push_constant]]
ConstantBuffer<AtmosphereView> view;

AtmosphereIntegral integrate_sky_view(float2 ndc)
{
    float3 center = float3(view.sun_direction.w, view.horizontal.w, view.vertical.w);
    float3 ray = normalize(center + ndc.x * view.horizontal.xyz + ndc.y * view.vertical.xyz);
    return integrate_atmosphere(view.medium, view.origin.xyz, ray, normalize(view.sun_direction.xyz));
}
