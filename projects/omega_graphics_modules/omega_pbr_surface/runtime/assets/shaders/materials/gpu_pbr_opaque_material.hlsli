#ifndef OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HLSLI
#define OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HLSLI

struct GpuPbrOpaqueMaterial
{
    float metallic_factor;
    float roughness_factor;
    float normal_scale;
    float occlusion_strength;

    float3 emissive_factor;
    uint double_sided;

    uint metallic_roughness_texture_index;
    uint normal_texture_index;
    uint occlusion_texture_index;
    uint emissive_texture_index;
};

#endif // OMEGA_PBR_SURFACE_GPU_PBR_OPAQUE_MATERIAL_HLSLI
