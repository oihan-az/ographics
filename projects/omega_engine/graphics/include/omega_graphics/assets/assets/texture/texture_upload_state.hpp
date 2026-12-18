#ifndef OMEGA_GRAPHICS_TEXTURE_UPLOAD_STATE_HPP
#define OMEGA_GRAPHICS_TEXTURE_UPLOAD_STATE_HPP

#include <omega_graphics/assets/assets/texture/gpu_texture_representation.hpp>
#include <omega_graphics/assets/upload/upload_progress.hpp>

#include <vector>

namespace omega::asset_detail
{

struct TextureUploadState
{
    std::shared_ptr<GpuTextureRepresentation> destination;

    UploadCursor cursor;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_TEXTURE_UPLOAD_STATE_HPP
