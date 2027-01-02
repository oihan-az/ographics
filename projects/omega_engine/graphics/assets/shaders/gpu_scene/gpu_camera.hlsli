#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HLSLI
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HLSLI

struct GpuCamera
{
    float4x4 view_projection;
    float4x4 inverse_view_projection;
    float4 position;
    float4 forward;
};

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_CAMERA_HLSLI
