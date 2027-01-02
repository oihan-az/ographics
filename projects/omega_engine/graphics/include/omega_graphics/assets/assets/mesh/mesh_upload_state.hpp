#ifndef OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
#define OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP

#include <omega_graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega_graphics/assets/upload/upload_progress.hpp>
#include <omega_graphics/assets/core/checked_size.hpp>

#include <ogfx/vertex_input.hpp>

#include <stdexcept>
#include <vector>

namespace omega::asset_detail
{

struct MeshUploadState
{
    std::shared_ptr<GpuMeshRepresentation> destination;

    std::vector<uint64_t> vertex_offsets;

    UploadCursor cursor;
};

inline uint64_t vertex_upload_offset(const GpuMeshDrawData& draw, const ogfx::VertexBindingDesc& source)
{
    for (const auto& stream : draw.vertex_bindings)
        if (stream.binding == source.binding)
            return add(stream.offset, mul(draw.geometry.first_vertex, source.stride));

    throw std::invalid_argument("Unknown vertex binding");
}

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
