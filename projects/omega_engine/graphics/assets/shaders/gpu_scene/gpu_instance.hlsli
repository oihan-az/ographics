#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HLSLI
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HLSLI

struct GpuInstance
{
    float4x4 model;
    uint geometry_index;
    uint material_reference_index;
    uint2 padding;
};

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_INSTANCE_HLSLI
