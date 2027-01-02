#ifndef OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
#define OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP

#include <omega_graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega_graphics/assets/upload/upload_progress.hpp>

namespace omega::asset_detail
{

struct MeshUploadState
{
    std::shared_ptr<GpuMeshRepresentation> destination;

    std::vector<uint64_t> vertex_offsets;

    UploadCursor cursor;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
