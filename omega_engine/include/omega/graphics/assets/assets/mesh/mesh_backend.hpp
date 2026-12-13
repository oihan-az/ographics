#ifndef OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega/graphics/assets/upload/gpu_upload_manager.hpp>

namespace omega::asset_detail
{

class MeshBackend
{
    struct Page;
    struct Range
    {
        std::shared_ptr<Page> page;
        uint64_t offset = 0;
        uint64_t size = 0;
    };
    struct Page
    {
        std::unique_ptr<ogfx::Buffer> buffer;
        std::vector<std::weak_ptr<Range>> ranges;
    };

  public:
    MeshBackend(const ogfx::PhysicalDevice& physical, const ogfx::Device& device, uint64_t page_size = 16ull * 1024 * 1024)
        : m_physical(physical), m_device(device), m_page_size(page_size) {}

    std::shared_ptr<GpuMeshRepresentation> upload(const MeshAsset&, uint64_t version, GpuUploadManager::Batch&, uint64_t additional_budget);
    uint64_t committed_bytes() const;
    void trim();

  private:
    std::shared_ptr<Range> allocate(uint64_t bytes, uint64_t additional_budget);

    const ogfx::PhysicalDevice& m_physical;
    const ogfx::Device& m_device;
    uint64_t m_page_size;
    std::vector<std::shared_ptr<Page>> m_pages;
};

} // namespace omega::asset_detail

#endif OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP
