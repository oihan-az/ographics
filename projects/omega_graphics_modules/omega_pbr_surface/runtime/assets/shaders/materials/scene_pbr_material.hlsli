#ifndef OMEGA_PBR_SURFACE_SCENE_PBR_MATERIAL_HLSLI
#define OMEGA_PBR_SURFACE_SCENE_PBR_MATERIAL_HLSLI

#include "materials/scene_opaque_material.hlsli"
#include "materials/gpu_pbr_opaque_material.hlsli"

[[vk::binding(5, 0)]] StructuredBuffer<GpuPbrOpaqueMaterial> scene_pbr_materials;

GpuPbrOpaqueMaterial load_scene_pbr_material(GpuMaterialReference material_ref)
{
    return scene_pbr_materials[material_ref.surface_material_index];
}

#endif // OMEGA_PBR_SURFACE_SCENE_PBR_MATERIAL_HLSLI
