#include "cubemap/cubemap.hlsli"
#include "environment_map/atmosphere.hlsli"

struct EnvironmentConstants
{
    float4 camera_position;
    float4 sun_direction;
    float4 sun_radiance;
    AtmosphereMedium medium;
};

[[vk::push_constant]]
ConstantBuffer<EnvironmentConstants> constants;

[[vk::binding(0, 0)]]
RWTexture2DArray<half4> environment_map;

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height, layers;
    environment_map.GetDimensions(width, height, layers);

    if (dispatch_id.x >= width || dispatch_id.y >= height || dispatch_id.z >= 6)
        return;

    float2 uv = (float2(dispatch_id.xy) + 0.5f) / float2(width, height);
    uv = uv * 2.0f - 1.0f;

    float3 direction = cubemap_direction(dispatch_id.z, uv);
    AtmosphereIntegral sky = integrate_atmosphere(constants.medium, constants.camera_position.xyz,
                                                  direction, normalize(constants.sun_direction.xyz));
    float3 radiance = (sky.rayleigh + sky.mie) * constants.sun_radiance.rgb;

    environment_map[dispatch_id] = float4(radiance, 1.0f);
}
