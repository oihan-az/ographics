#ifndef OMEGA_GRAPHICS_ASSET_RESOLVED_MATERIAL_HPP
#define OMEGA_GRAPHICS_ASSET_RESOLVED_MATERIAL_HPP

#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/graphics/assets/acquisition/asset_acquisition.hpp>
#include <omega/graphics/assets/assets/texture/gpu_texture_representation.hpp>
#include <omega/texture/texture_handle.hpp>

#include <vector>
#include <any>

namespace omega
{

struct ResolvedTexture
{
    TextureHandle requested;
    const GpuTextureView* view = nullptr;
    AssetAvailability availability = AssetAvailability::Pending;
};

struct ResolvedMaterial
{
    AssetId id;
    uint64_t revision = 0;
    AssetAvailability availability = AssetAvailability::Ready;
    std::any parameters;
    std::vector<ResolvedTexture> textures;
    std::vector<ResolvedMaterial> dependencies;

    template <typename T> const T* get() const { return std::any_cast<T>(&parameters); }
    bool usable() const
    {
        return availability == AssetAvailability::Ready || 
               availability == AssetAvailability::Degraded ||
               availability == AssetAvailability::Fallback;
    }
};

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_RESOLVED_MATERIAL_HPP
