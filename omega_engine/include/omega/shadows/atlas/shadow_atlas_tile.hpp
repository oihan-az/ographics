#ifndef OMEGA_SHADOW_ATLAS_TILE_HPP
#define OMEGA_SHADOW_ATLAS_TILE_HPP

#include <omega/core/handle.hpp>

namespace omega
{

struct ShadowAtlasTile
{
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t size = 0;
};

struct ShadowAtlasTileHandle : public Handle<ShadowAtlasTile>
{
};

} // namespace omega

#endif // OMEGA_SHADOW_ATLAS_TILE_HPP
