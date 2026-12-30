#include "pbr/opaque_lighting.hlsli"
#include "camera/projection.hlsli"

[[vk::binding(5, 3)]] Texture2D<float4> base_color_metallic;
[[vk::binding(6, 3)]] Texture2D<float4> normal_roughness;
[[vk::binding(7, 3)]] Texture2D<float4> emissive_occlusion;
[[vk::binding(8, 3)]] Texture2D<float> scene_depth;

[[vk::binding(9, 3)]]
[[vk::image_format("rgba16f")]]
RWTexture2D<float4> output_image;

struct LightingConstants
{
    float4x4 inverse_view_projection;
    uint directional_light_count;
    uint point_light_count;
    uint spot_light_count;
    uint padding;
    float4 camera_position;
    float4 camera_forward;
    float4 clear_color;
};

[[vk::push_constant]]
ConstantBuffer<LightingConstants> constants;

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint width, height;
    output_image.GetDimensions(width, height);
    if (dispatch_id.x >= width || dispatch_id.y >= height)
        return;

    const int3 pixel = int3(dispatch_id.xy, 0);
    const float depth = scene_depth.Load(pixel);
    if (depth >= 1.0f)
    {
        // Preserve the configured clear color, including transparent preview backgrounds.
        output_image[dispatch_id.xy] = constants.clear_color;
        return;
    }

    const float2 position = float2(dispatch_id.xy) + 0.5f;
    const float2 uv = position / float2(width, height);
    const float4 base = base_color_metallic.Load(pixel);
    const float4 normal = normal_roughness.Load(pixel);
    const float4 emission = emissive_occlusion.Load(pixel);

    PbrSurface surface;
    surface.position = reconstruct_world_position(constants.inverse_view_projection, uv, depth);
    surface.view_direction = normalize(constants.camera_position.xyz - surface.position);
    surface.base_color = base.rgb;
    surface.metallic = base.a;
    surface.normal = normalize(normal.xyz);
    surface.roughness = normal.w;

    const float camera_depth = dot(surface.position - constants.camera_position.xyz, constants.camera_forward.xyz);

    const float3 direct_lighting = evaluate_pbr_lighting(
        surface,
        camera_depth,
        directional_lights, constants.directional_light_count,
        point_lights, constants.point_light_count,
        spot_lights, constants.spot_light_count,
        directional_shadow_lookup,
        spot_shadow_lookup,
        point_shadow_lookup,
        directional_shadow_data,
        spot_shadow_data,
        point_shadow_data,
        shadow_views,
        shadow_atlases,
        shadow_sampler,
        shadow_depth_sampler,
        position);

    const float3 indirect_specular = evaluate_specular_ibl(surface, prefiltered_environment, environment_sampler, brdf_lut, brdf_lut_sampler);
    const float3 indirect_diffuse = evaluate_diffuse_ibl(surface, irradiance_map, environment_sampler);

    const float3 indirect_lighting = emission.a * (indirect_diffuse + indirect_specular);
    output_image[dispatch_id.xy] = float4(direct_lighting + indirect_lighting + emission.rgb, 1.0f);
}
