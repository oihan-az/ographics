#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP

#include <omega/graphics/assets/assets/texture/gpu_texture_representation.hpp>
#include <omega/graphics/assets/assets/texture/texture_upload_state.hpp>
#include <omega/graphics/assets/upload/gpu_upload_manager.hpp>

namespace omega::asset_detail
{

class TextureBackend
{
  public:
    TextureBackend(const ogfx::PhysicalDevice& physical, const ogfx::Device& device)
        : m_physical(physical), m_device(device) {}

    TextureUploadState begin_upload(const TextureAsset& asset, uint64_t version, uint64_t additional_budget);
    UploadStep upload_chunk(const TextureAsset& asset, const TextureUploadState& state, UploadCursor cursor, GpuUploadManager::Batch& batch, uint64_t byte_budget);
    uint64_t committed_bytes() const;
    void trim();

  private:
    const ogfx::PhysicalDevice& m_physical;
    const ogfx::Device& m_device;
    std::vector<std::weak_ptr<GpuTextureRepresentation>> m_representations;
};

} // namespace omega::asset_detail

#endif OMEGA_GRAPHICS_ASSET_TEXTURE_BACKEND_HPP
