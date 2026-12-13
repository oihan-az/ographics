#ifndef OMEGA_GRAPHICS_UPLOAD_PROGRESS_HPP
#define OMEGA_GRAPHICS_UPLOAD_PROGRESS_HPP

#include <cstddef>
#include <cstdint>

namespace omega::asset_detail
{

struct UploadCursor
{
    std::size_t region = 0;

    uint64_t offset = 0;

    bool finished = false;
};

struct UploadStep
{
    UploadCursor next;

    uint64_t bytes = 0;
};

} // namespace omega::asset_detail

#endif