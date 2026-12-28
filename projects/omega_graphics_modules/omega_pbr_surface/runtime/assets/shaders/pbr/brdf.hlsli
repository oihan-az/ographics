#ifndef OMEGA_PBR_BRDF_HLSLI
#define OMEGA_PBR_BRDF_HLSLI

#include "pbr/pbr_surface.hlsli"
#include "pbr/fresnel.hlsli"
#include "pbr/distribution.hlsli"
#include "pbr/geometry.hlsli"
#include "pbr/energy.hlsli"

struct PbrBrdfTerms
{
    float3 diffuse;
    float3 specular;
    float3 fresnel;
    float distribution;
    float geometry;
    float NdotL;
};

PbrBrdfTerms evaluate_pbr_terms(PbrSurface surface, float3 light_direction)
{
    float3 N = normalize(surface.normal);
    float3 V = normalize(surface.view_direction);
    float3 L = normalize(light_direction);
    float NdotL = saturate(dot(N, L));
    float NdotV = saturate(dot(N, V));
    if (NdotL <= 0.0f || NdotV <= 0.0f)
        return (PbrBrdfTerms)0;
    
    float3 H = normalize(V + L);
    float NdotH = saturate(dot(N, H));
    float VdotH = saturate(dot(V, H));

    // Base reflectance
    float3 F0 = base_reflectance(surface.base_color, surface.metallic);

    // Cook-Torrance specular BRDF
    float NDF = distribution_ggx(NdotH, surface.roughness);
    float G = geometry_smith(NdotV, NdotL, surface.roughness);
    float3 F = fresnel_schlick(VdotH, F0);

    float3 numerator = NDF * G * F;
    float denominator = max(4.0f * NdotV * NdotL, 0.0001f);

    float3 specular = numerator / denominator;

    float3 kD = energy_conservation(F, surface.metallic);
    float3 diffuse = kD * surface.base_color / PBR_PI;

    PbrBrdfTerms terms;
    terms.diffuse = diffuse;
    terms.specular = specular;
    terms.fresnel = F;
    terms.distribution = NDF;
    terms.geometry = G;
    terms.NdotL = NdotL;
    return terms;
}

float3 evaluate_pbr_brdf(PbrSurface surface, float3 light_direction, float3 radiance)
{
    const PbrBrdfTerms terms = evaluate_pbr_terms(surface, light_direction);
    return (terms.diffuse + terms.specular) * radiance * terms.NdotL;
}

#endif // OMEGA_PBR_BRDF_HLSLI
