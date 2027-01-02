#ifndef OMEGA_GRAPHICS_ASSET_MESH_GPU_REPRESENTATION_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_GPU_REPRESENTATION_HPP

#include <ogfx/buffer.hpp>
#include <ogfx/index_type.hpp>

#include <cstdint>
#include <vector>
#include <memory>

namespace omega
{

namespace asset_detail
{
struct MeshAllocation;
} // namespace asset_detail

struct GpuMeshVertexBinding
{
    const ogfx::Buffer* buffer = nullptr;
    uint32_t binding = 0;
    uint64_t offset = 0;
};

struct GpuMeshDrawData
{
    std::vector<GpuMeshVertexBinding> vertex_bindings;

    const ogfx::Buffer* index_buffer = nullptr;
    uint64_t index_offset = 0;
    ogfx::IndexType index_type = ogfx::IndexType::UInt32;

    uint32_t vertex_count = 0;
    uint32_t index_count = 0;

    bool is_indexed() const { return index_count > 0; }
    bool is_valid() const { return !vertex_bindings.empty() && (!is_indexed() || index_buffer); }
};

struct GpuMeshRepresentation
{
    GpuMeshDrawData draw;
    uint64_t version = 0;
    uint64_t bytes = 0;
    std::shared_ptr<const asset_detail::MeshAllocation> allocation;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_MESH_GPU_REPRESENTATION_HPP
