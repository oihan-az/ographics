#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP

#include <omega/graphics/assets/assets/texture/gpu_texture_representation.hpp>
#include <omega/graphics/assets/upload/gpu_upload_manager.hpp>

namespace omega::asset_detail
{

class TextureBackend
{
  public:
    TextureBackend(const ogfx::PhysicalDevice& physical, const ogfx::Device& device)
        : m_physical(physical), m_device(device) {}

    std::shared_ptr<GpuTextureRepresentation> upload(const TextureAsset&, uint64_t version, GpuUploadManager::Batch&, uint64_t additional_budget);
    uint64_t committed_bytes() const;
    void trim();

  private:
    const ogfx::PhysicalDevice& m_physical;
    const ogfx::Device& m_device;
    std::vector<std::weak_ptr<GpuTextureRepresentation>> m_representations;
};

} // namespace omega::asset_detail

#endif OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP
