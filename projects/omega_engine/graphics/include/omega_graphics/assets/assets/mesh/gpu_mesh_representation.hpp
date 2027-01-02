#ifndef OMEGA_GRAPHICS_ASSET_MESH_GPU_REPRESENTATION_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_GPU_REPRESENTATION_HPP

#include <ogfx/buffer.hpp>
#include <ogfx/index_type.hpp>
#include <ogfx/commands/binding_commands.hpp>

#include <cstdint>
#include <memory>
#include <span>

namespace omega
{

namespace asset_detail
{
struct MeshAllocation;
} // namespace asset_detail

struct GpuMeshDrawData
{
    // Borrowed from the page while the mesh representation is protected
    std::span<const ogfx::VertexBufferBindInfo> vertex_bindings;

    const ogfx::Buffer* index_buffer = nullptr;
    ogfx::IndexType index_type = ogfx::IndexType::UInt32;

    uint32_t first_vertex = 0;
    uint32_t first_index = 0;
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
