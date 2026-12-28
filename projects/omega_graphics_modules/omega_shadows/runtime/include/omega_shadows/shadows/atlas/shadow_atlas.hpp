#ifndef OMEGA_SHADOW_ATLAS_HPP
#define OMEGA_SHADOW_ATLAS_HPP

#include <bit>
#include <cstdint>

namespace omega
{

struct ShadowAtlasSettings
{
    uint32_t resolution = 4096;
    uint32_t max_atlases = 4;

    uint32_t min_tile_resolution = 128;
    uint32_t max_tile_resolution = 4096;

    bool operator==(const ShadowAtlasSettings&) const = default;
    bool valid() const
    {
        return max_atlases > 0 && std::has_single_bit(resolution) && std::has_single_bit(min_tile_resolution) &&
               std::has_single_bit(max_tile_resolution) && min_tile_resolution <= max_tile_resolution &&
               max_tile_resolution <= resolution;
    }
};

} // namespace omega

#endif // OMEGA_SHADOW_ATLAS_HPP
