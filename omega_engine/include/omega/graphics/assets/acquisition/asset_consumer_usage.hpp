#ifndef OMEGA_GRAPHICS_ASSET_CONSUMER_USAGE_HPP
#define OMEGA_GRAPHICS_ASSET_CONSUMER_USAGE_HPP

#include <omega/graphics/assets/acquisition/asset_acquisition.hpp>

#include <cstdint>

namespace omega
{

struct AssetAcquisitionStats
{
    uint64_t requested = 0;
    uint64_t usable = 0;
    uint64_t ready = 0;

    void record(AssetAvailability availability)
    {
        ++requested;

        switch (availability)
        {
        case AssetAvailability::Ready:
            ++ready;
            ++usable;
            break;

        case AssetAvailability::Degraded:
        case AssetAvailability::Fallback:
            ++usable;
            break;

        default:
            break;
        }
    }

    bool was_requested() const
    {
        return requested != 0;
    }

    bool fully_ready() const
    {
        return requested != 0 && ready == requested;
    }
};

struct AssetConsumerUsage
{
    AssetAcquisitionStats cpu;
    AssetAcquisitionStats gpu;

    bool was_requested() const
    {
        return cpu.was_requested() || gpu.was_requested();
    }
};

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_CONSUMER_USAGE_HPP