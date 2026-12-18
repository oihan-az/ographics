#ifndef OMEGA_GRAPHICS_ASSET_CHECKED_SIZE_HPP
#define OMEGA_GRAPHICS_ASSET_CHECKED_SIZE_HPP

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace omega::asset_detail
{

inline uint64_t add(uint64_t a, uint64_t b)
{
    if (b > std::numeric_limits<uint64_t>::max() - a)
        throw std::overflow_error("Asset size overflow");

    return a + b;
}
inline uint64_t mul(uint64_t a, uint64_t b)
{
    if (a && b > std::numeric_limits<uint64_t>::max() / a)
        throw std::overflow_error("Asset size overflow");

    return a * b;
}

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_CHECKED_SIZE_HPP
