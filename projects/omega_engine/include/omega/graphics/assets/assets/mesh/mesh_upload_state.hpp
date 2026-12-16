#ifndef OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
#define OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP

#include <omega/graphics/assets/assets/mesh/gpu_mesh_representation.hpp>
#include <omega/graphics/assets/upload/upload_progress.hpp>

namespace omega::asset_detail
{

struct MeshUploadState
{
    std::shared_ptr<GpuMeshRepresentation> destination;

    UploadCursor cursor;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_MESH_UPLOAD_STATE_HPP
