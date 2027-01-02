#ifndef OMEGA_GRAPHICS_GPU_SCENE_SCENE_BUFFERS_HLSLI
#define OMEGA_GRAPHICS_GPU_SCENE_SCENE_BUFFERS_HLSLI

#include "gpu_scene/gpu_camera.hlsli"
#include "gpu_scene/gpu_geometry.hlsli"
#include "gpu_scene/gpu_instance.hlsli"
#include "gpu_scene/gpu_material_reference.hlsli"

[[vk::binding(0, 0)]] ConstantBuffer<GpuCamera> scene_camera;
[[vk::binding(1, 0)]] StructuredBuffer<GpuGeometry> scene_geometries;
[[vk::binding(2, 0)]] StructuredBuffer<GpuInstance> scene_instances;
[[vk::binding(3, 0)]] StructuredBuffer<GpuMaterialReference> scene_material_references;

#endif // OMEGA_GRAPHICS_GPU_SCENE_SCENE_BUFFERS_HLSLI
