#ifndef OMEGA_PBR_OPAQUE_LIGHTING_HLSLI
#define OMEGA_PBR_OPAQUE_LIGHTING_HLSLI

#include "pbr/pbr.hlsli"
#include "pbr/ibl.hlsli"

// Set 0: Lights

[[vk::binding(0, 0)]]
StructuredBuffer<DirectionalLight> directional_lights;

[[vk::binding(1, 0)]]
StructuredBuffer<PointLight> point_lights;

[[vk::binding(2, 0)]]
StructuredBuffer<SpotLight> spot_lights;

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

#endif // OMEGA_PBR_OPAQUE_LIGHTING_HLSLI
