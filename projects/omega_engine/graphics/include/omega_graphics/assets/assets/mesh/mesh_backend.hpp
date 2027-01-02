#ifndef OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP

#include <omega_graphics/assets/assets/mesh/mesh_allocation.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_upload_state.hpp>
#include <omega_graphics/assets/upload/gpu_upload_manager.hpp>

namespace omega::asset_detail
{

class MeshBackend
{
    struct VertexPoolEntry
    {
        std::shared_ptr<VertexPage> page;
        std::weak_ptr<IndexPage> preferred_indices;
    };

  public:
    MeshBackend(const ogfx::PhysicalDevice& physical, const ogfx::Device& device,
                uint64_t page_size = 16ull * 1024 * 1024)
        : m_physical(physical), m_device(device), m_page_size(page_size)
    {
    }

    MeshUploadState begin_upload(const MeshMetadata& metadata, uint64_t version, uint64_t additional_budget);
    static UploadChunk plan_chunk(const MeshMetadata& metadata, UploadCursor cursor, uint64_t byte_budget);
    void record_chunk(const MeshUploadState& state, const UploadChunk& chunk, std::span<const std::byte> bytes,
                      GpuUploadManager::Batch& batch);
    uint64_t committed_bytes() const;
    void trim();

  private:
    std::shared_ptr<MeshAllocation> allocate(const MeshMetadata& meta, const VertexPageLayout& layout, uint64_t budget,
                                             uint64_t target_bytes);

    const ogfx::PhysicalDevice& m_physical;
    const ogfx::Device& m_device;
    uint64_t m_page_size;
    std::vector<VertexPoolEntry> m_vertex_pages;
    std::vector<std::shared_ptr<IndexPage>> m_index_pages;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_MESH_BACKEND_HPP
