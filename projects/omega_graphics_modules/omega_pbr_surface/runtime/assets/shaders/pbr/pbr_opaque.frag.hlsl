#include "pbr/pbr.hlsli"
#include "pbr/specular_aa.hlsli"
#include "pbr/ibl.hlsli"
#include "normal_mapping/normal_mapping.hlsli"
#include "materials/alpha_mask.hlsli"

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 world_position : POSITION1;
};

struct PSOutput
{
    float4 color : SV_TARGET0;
};

// Set 0: Lights

[[vk::binding(0, 0)]]
StructuredBuffer<DirectionalLight> directional_lights;

[[vk::binding(1, 0)]]
StructuredBuffer<PointLight> point_lights;

[[vk::binding(2, 0)]]
StructuredBuffer<SpotLight> spot_lights;

// Set 1: Opaque material

[[vk::binding(0, 1)]]
Texture2D<float4> base_color_texture;

[[vk::binding(1, 1)]]
SamplerState material_sampler;

// Set 2: PBR-specific material

[[vk::binding(0, 2)]]
Texture2D<float4> metallic_roughness_texture;

[[vk::binding(1, 2)]]
Texture2D<float4> normal_texture;

[[vk::binding(2, 2)]]
Texture2D<float4> occlusion_texture;

[[vk::binding(3, 2)]]
Texture2D<float4> emissive_texture;

// Set 3: IBL

[[vk::binding(0, 3)]]
TextureCube<half4> prefiltered_environment;

[[vk::binding(1, 3)]]
SamplerState environment_sampler;

[[vk::binding(2, 3)]]
Texture2D<half2> brdf_lut;

[[vk::binding(3, 3)]]
SamplerState brdf_lut_sampler;

[[vk::binding(4, 3)]]
TextureCube<half4> irradiance_map;

[[vk::binding(0, 4)]]
StructuredBuffer<AtlasShadowHeader> directional_shadow_data;

[[vk::binding(1, 4)]]
StructuredBuffer<AtlasShadowHeader> spot_shadow_data;

[[vk::binding(2, 4)]]
StructuredBuffer<AtlasShadowHeader> point_shadow_data;

[[vk::binding(3, 4)]]
StructuredBuffer<ShadowLookup> directional_shadow_lookup;

[[vk::binding(4, 4)]]
StructuredBuffer<ShadowLookup> spot_shadow_lookup;

[[vk::binding(5, 4)]]
StructuredBuffer<ShadowLookup> point_shadow_lookup;

[[vk::binding(6, 4)]]
SamplerComparisonState shadow_sampler;

[[vk::binding(7, 4)]]
SamplerState shadow_depth_sampler;

[[vk::binding(8, 4)]]
StructuredBuffer<AtlasShadowView> shadow_views;

[[vk::binding(0, 5)]]
Texture2D<float> shadow_atlases[];

struct FragmentConstants
{
    [[vk::offset(128)]]
    uint directional_light_count;

    uint point_light_count;
    uint spot_light_count;
    uint padding;

    float4 factors;
    float4 base_color;
    float4 emissive;

    uint flags;
    float alpha_cutoff;
    float normal_variance_scale;
    float mip_variance_scale;

    float4 camera_position;
    float4 camera_forward;
};

[[vk::push_constant]]
ConstantBuffer<FragmentConstants> constants;

static const uint HAS_BASE_COLOR = 1u << 0;
static const uint HAS_METALLIC_ROUGHNESS = 1u << 1;
static const uint HAS_NORMAL = 1u << 2;
static const uint HAS_OCCLUSION = 1u << 3;
static const uint HAS_EMISSIVE = 1u << 4;
static const uint ALPHA_MASK_ENABLED = 1u << 5;

PSOutput PSMain(PSInput input)
{
    PSOutput output;
    const uint flags = constants.flags;

    float4 base_color = constants.base_color;
    if ((flags & HAS_BASE_COLOR) != 0)
        base_color *= base_color_texture.Sample(material_sampler, input.uv);

    float3 N = normalize(input.normal);
    float mip_variance = 0.0f;
    if ((flags & HAS_NORMAL) != 0)
    {
        const float3 sampled_normal = normal_texture.Sample(material_sampler, input.uv).xyz;
        mip_variance = normal_map_variance(sampled_normal);
        N = normal_mapping(input.normal, input.tangent, sampled_normal, constants.factors.z);
    }
    const float geometric_variance = geometric_normal_variance(N);

    float metallic = constants.factors.x;
    float roughness = constants.factors.y;
    if ((flags & HAS_METALLIC_ROUGHNESS) != 0)
    {
        const float4 mr = metallic_roughness_texture.Sample(material_sampler, input.uv);
        roughness *= mr.g;
        metallic *= mr.b;
    }
    metallic = saturate(metallic);
    if (constants.normal_variance_scale > 0.0f || constants.mip_variance_scale > 0.0f)
    {
        const float variance = geometric_variance * constants.normal_variance_scale
                             + mip_variance * constants.mip_variance_scale;
        roughness = filter_specular_roughness(roughness, variance);
    }
    roughness = clamp(roughness, 0.04f, 1.0f);

    float3 emissive = constants.emissive.rgb;
    if ((flags & HAS_EMISSIVE) != 0)
        emissive *= emissive_texture.Sample(material_sampler, input.uv).rgb;

    if ((flags & ALPHA_MASK_ENABLED) != 0)
        apply_alpha_mask(base_color.a, constants.alpha_cutoff);
    
    PbrSurface surface;
    surface.position = input.world_position;
    surface.normal = N;
    surface.base_color = base_color.rgb;
    surface.metallic = metallic;
    surface.roughness = roughness;
    surface.view_direction = normalize(constants.camera_position.xyz - input.world_position);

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
        input.position.xy);

    const float3 indirect_specular = evaluate_specular_ibl(surface, prefiltered_environment, environment_sampler, brdf_lut, brdf_lut_sampler);
    const float3 indirect_diffuse = evaluate_diffuse_ibl(surface, irradiance_map, environment_sampler);

    output.color = float4(direct_lighting + indirect_diffuse + indirect_specular + emissive, 1.0f);
    return output;
}
