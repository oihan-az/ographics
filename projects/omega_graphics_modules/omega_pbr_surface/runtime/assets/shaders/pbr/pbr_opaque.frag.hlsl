#include "pbr/opaque_surface.hlsli"

struct GBufferOutput
{
    float4 base_color_metallic : SV_Target0;
    float4 normal_roughness : SV_Target1;
    float4 emissive_occlusion : SV_Target2;
};

GBufferOutput PSMain(PSInput input)
{
    const OpaqueSurfaceSample material = sample_opaque_surface(input, false);
    GBufferOutput output;
    output.base_color_metallic = float4(material.surface.base_color, material.surface.metallic);
    output.normal_roughness = float4(material.surface.normal, material.surface.roughness);
    output.emissive_occlusion = float4(material.emissive, material.occlusion);
    return output;
}
