#ifndef OMEGA_PBR_SURFACE_PACK_PBR_OPAQUE_MATERIAL_HPP
#define OMEGA_PBR_SURFACE_PACK_PBR_OPAQUE_MATERIAL_HPP

#include <omega_opaque_material/gpu_scene/pack_opaque_material.hpp>
#include <omega_pbr_surface/gpu_scene/gpu_pbr_opaque_material.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>

namespace omega
{

inline std::optional<uint32_t> pack_pbr_opaque_reference(const ResolvedMaterial& surface,
                                                         GpuSceneMaterialTable<GpuMaterialReference>& references,
                                                         GpuSceneMaterialTable<GpuOpaqueMaterial>& opaque,
                                                         GpuSceneMaterialTable<GpuPbrOpaqueMaterial>& pbr,
                                                         GpuSceneTextureTable& textures)
{
    const auto* src = surface.get<PbrOpaqueMaterial>();
    if (!surface.usable() || !src || surface.dependencies.size() != 1)
        return std::nullopt;

    const auto& base = surface.dependencies.front();
    if (!base.usable() || !base.get<OpaqueMaterial>())
        return std::nullopt;

    return references.get_or_add(surface.id,
                                 [&]
                                 {
                                     if (surface.textures.size() != GpuMaterialTraits<PbrOpaqueMaterial>::texture_count)
                                         throw std::invalid_argument("Invalid resolved PBR texture slots");

                                     GpuMaterialReference ref{};
                                     ref.base_material_index = pack_opaque_base(base, opaque, textures);
                                     ref.surface_material_index = pbr.get_or_add(
                                         surface.id,
                                         [&]
                                         {
                                             GpuPbrOpaqueMaterial dst{};
                                             dst.metallic_factor = src->metallic_factor;
                                             dst.roughness_factor = src->roughness_factor;
                                             dst.normal_scale = src->normal_scale;
                                             dst.occlusion_strength = src->occlusion_strength;
                                             dst.emissive_factor[0] = src->emissive_factor.x;
                                             dst.emissive_factor[1] = src->emissive_factor.y;
                                             dst.emissive_factor[2] = src->emissive_factor.z;
                                             dst.double_sided = src->double_sided ? 1u : 0u;

                                             const auto& slots = surface.textures;
                                             dst.metallic_roughness_texture_index = textures.index_for(slots.at(0));
                                             dst.normal_texture_index = textures.index_for(slots.at(1));
                                             dst.occlusion_texture_index = textures.index_for(slots.at(2));
                                             dst.emissive_texture_index = textures.index_for(slots.at(3));
                                             return dst;
                                         });
                                     return ref;
                                 });
}

} // namespace omega

#endif // OMEGA_PBR_SURFACE_PACK_PBR_OPAQUE_MATERIAL_HPP
