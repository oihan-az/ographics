#ifndef OMEGA_OPAQUE_MATERIAL_PACK_OPAQUE_MATERIAL_HPP
#define OMEGA_OPAQUE_MATERIAL_PACK_OPAQUE_MATERIAL_HPP

#include <omega_graphics/gpu_scene/gpu_material_reference.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_material_table.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_texture_table.hpp>
#include <omega_opaque_material/gpu_scene/gpu_opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>

#include <algorithm>
#include <optional>

namespace omega
{

inline uint32_t pack_opaque_base(const ResolvedMaterial& base, GpuSceneMaterialTable<GpuOpaqueMaterial>& opaque,
                                 GpuSceneTextureTable& textures)
{
    return opaque.get_or_add(base.id,
                             [&]
                             {
                                 const auto* src = base.get<OpaqueMaterial>();
                                 if (!base.usable() || !src ||
                                     base.textures.size() != GpuMaterialTraits<OpaqueMaterial>::texture_count)
                                     throw std::invalid_argument("Invalid resolved opaque material");

                                 GpuOpaqueMaterial dst{};
                                 dst.base_color_factor = src->base_color_factor;
                                 dst.base_color_texture_index = textures.index_for(base.textures.at(0));
                                 dst.alpha_cutoff = std::clamp(src->alpha_cutoff, 0.0f, 1.0f);
                                 dst.alpha_mask = src->alpha_mask ? 1u : 0u;
                                 return dst;
                             });
}

inline std::optional<uint32_t> pack_opaque_reference(const ResolvedMaterial& base,
                                                     GpuSceneMaterialTable<GpuMaterialReference>& references,
                                                     GpuSceneMaterialTable<GpuOpaqueMaterial>& opaque,
                                                     GpuSceneTextureTable& textures)
{
    if (!base.usable() || !base.get<OpaqueMaterial>())
        return std::nullopt;

    return references.get_or_add(
        base.id, [&] { return GpuMaterialReference{pack_opaque_base(base, opaque, textures), UINT32_MAX}; });
}

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_PACK_OPAQUE_MATERIAL_HPP
