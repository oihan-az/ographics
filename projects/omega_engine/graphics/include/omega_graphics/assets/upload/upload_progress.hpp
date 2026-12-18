#ifndef OMEGA_GRAPHICS_UPLOAD_PROGRESS_HPP
#define OMEGA_GRAPHICS_UPLOAD_PROGRESS_HPP

#include <cstddef>
#include <cstdint>

namespace omega::asset_detail
{

struct UploadCursor
{
    size_t region = 0;

    uint64_t offset = 0;

    bool finished = false;

    bool operator==(const UploadCursor&) const = default;
};

struct UploadChunk
{
    UploadCursor begin;

    UploadCursor next;

    size_t source_region = 0;
    uint64_t source_offset = 0;
    uint64_t source_bytes = 0;

    // Includes padding required by the GPU copy
    uint64_t transfer_bytes = 0;

    explicit operator bool() const { return source_bytes != 0; }
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_UPLOAD_PROGRESS_HPP
