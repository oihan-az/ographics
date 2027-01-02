#ifndef OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HLSLI
#define OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HLSLI

struct GpuOpaqueMaterial
{
    float4 base_color_factor;

    uint base_color_texture_index;
    float alpha_cutoff;
    uint alpha_mask;
    uint padding;
};

#endif // OMEGA_OPAQUE_MATERIAL_GPU_OPAQUE_MATERIAL_HLSLI
