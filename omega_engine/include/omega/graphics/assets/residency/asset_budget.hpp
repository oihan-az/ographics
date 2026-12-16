#ifndef OMEGA_GRAPHICS_ASSET_BUDGET_HPP
#define OMEGA_GRAPHICS_ASSET_BUDGET_HPP

#include <chrono>
#include <cstdint>

namespace omega
{

struct AssetBudget
{
    uint64_t cpu_bytes = 512ull * 1024 * 1024;
    uint64_t gpu_bytes = 512ull * 1024 * 1024;

    uint64_t upload_bytes_per_update = 64ull * 1024 * 1024;
    uint64_t upload_chunk_bytes = 4ull * 1024 * 1024;
    uint64_t cpu_streaming_bytes = 64ull * 1024 * 1024;

    std::chrono::seconds cpu_idle{30};
    std::chrono::seconds gpu_idle{10};
    std::chrono::seconds minimum_idle{30};
};

struct AssetMemoryStats
{
    uint64_t cpu_payload_bytes = 0;
    uint64_t cpu_loading_reserved_bytes = 0;
    uint64_t mesh_page_bytes = 0;
    uint64_t texture_bytes = 0;
    uint64_t staging_bytes = 0;
    uint64_t cpu_streaming_bytes = 0;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_BUDGET_HPP
