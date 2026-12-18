#ifndef OMEGA_GRAPHICS_ASSET_MATERIAL_BINDINGS_HPP
#define OMEGA_GRAPHICS_ASSET_MATERIAL_BINDINGS_HPP

#include <omega_graphics/assets/assets/material/material_binding_cache.hpp>
#include <omega_graphics/material/gpu_material_traits.hpp>

namespace omega
{

template <typename T> ogfx::ResourceSetLayoutDesc material_layout()
{
    return MaterialBindingCache::layout_desc(GpuMaterialTraits<T>::texture_count,
                                             GpuMaterialTraits<T>::sampler_binding);
}

template <typename T>
const ogfx::ResourceSet* bind_material(MaterialBindingCache& cache, const ResolvedMaterial& material,
                                       const ogfx::ResourceSetLayout& layout, AssetUsageContext& usage,
                                       const ogfx::Sampler* sampler)
{
    return cache.acquire(material, layout, usage, sampler, GpuMaterialTraits<T>::sampler_binding);
}

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_MATERIAL_BINDINGS_HPP
