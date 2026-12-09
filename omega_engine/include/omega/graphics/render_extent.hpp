#ifndef OMEGA_RENDER_EXTENT_HPP
#define OMEGA_RENDER_EXTENT_HPP

#include <cstdint>

namespace omega
{

struct RenderExtent
{
    uint32_t width = 0;
    uint32_t height = 0;

    bool is_valid() const
    {
        return width > 0 && height > 0;
    }

    bool operator==(const RenderExtent&) const = default;
};

} // namespace omega

#endif // OMEGA_RENDER_EXTENT_HPP