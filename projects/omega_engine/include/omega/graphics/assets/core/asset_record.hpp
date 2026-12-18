#ifndef OMEGA_GRAPHICS_ASSET_RECORD_HPP
#define OMEGA_GRAPHICS_ASSET_RECORD_HPP

#include <omega/graphics/assets/core/asset_info.hpp>
#include <chrono>
#include <vector>

namespace omega
{
using AssetClock = std::chrono::steady_clock;
} // namespace omega

namespace omega::asset_detail
{

struct Record
{
    AssetInfo info;
    std::vector<ErasedHandle> dependencies;

    uint64_t cpu_epoch = 0;
    uint64_t gpu_epoch = 0;

    AssetPriority cpu_priority = AssetPriority::Background;
    AssetPriority gpu_priority = AssetPriority::Background;

    AssetClock::time_point last_cpu = AssetClock::now();
    AssetClock::time_point last_gpu = last_cpu;
    AssetClock::time_point first_cpu = last_cpu;
    AssetClock::time_point first_gpu = last_gpu;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_RECORD_HPP
