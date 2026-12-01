#ifndef OMEGA_SHADOW_ATLAS_HPP
#define OMEGA_SHADOW_ATLAS_HPP

#include <cstdint>

namespace omega
{

struct ShadowAtlasSettings
{
    uint32_t resolution = 4096;
    uint32_t max_atlases = 4;

    uint32_t min_tile_resolution = 128;
    uint32_t max_tile_resolution = 4096;
};

} // namespace omega

#endif // OMEGA_SHADOW_ATLAS_HPP
