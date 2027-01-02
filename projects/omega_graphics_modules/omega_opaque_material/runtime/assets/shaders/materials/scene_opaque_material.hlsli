#ifndef OMEGA_OPAQUE_MATERIAL_SCENE_OPAQUE_MATERIAL_HLSLI
#define OMEGA_OPAQUE_MATERIAL_SCENE_OPAQUE_MATERIAL_HLSLI

#include "gpu_scene/scene_buffers.hlsli"
#include "gpu_scene/scene_textures.hlsli"
#include "materials/gpu_opaque_material.hlsli"
#include "materials/alpha_mask.hlsli"

[[vk::binding(4, 0)]] StructuredBuffer<GpuOpaqueMaterial> scene_opaque_materials;

GpuOpaqueMaterial load_scene_opaque_material(GpuMaterialReference material_ref)
{
    return scene_opaque_materials[material_ref.base_material_index];
}

float4 sample_scene_base_color(GpuOpaqueMaterial material, SceneTextureCoordinates coords)
{
    const float4 white = float4(1.0f, 1.0f, 1.0f, 1.0f);
    return material.base_color_factor * sample_scene_texture(material.base_color_texture_index, coords, white);
}

void apply_scene_alpha_mask(GpuOpaqueMaterial material, float alpha)
{
    if (material.alpha_mask != 0u)
        apply_alpha_mask(alpha, material.alpha_cutoff);
}

#endif // OMEGA_OPAQUE_MATERIAL_SCENE_OPAQUE_MATERIAL_HLSLI
