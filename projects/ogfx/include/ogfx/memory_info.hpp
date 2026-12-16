#ifndef OGFX_MEMORY_INFO_HPP
#define OGFX_MEMORY_INFO_HPP

#include <cstdint>
#include <vector>

namespace ogfx
{

struct MemoryHeapInfo
{
    uint32_t index = 0;

    uint64_t size = 0;
    uint64_t usage = 0;
    uint64_t budget = 0;

    bool device_local = false;
};

struct MemoryInfo
{
    std::vector<MemoryHeapInfo> heaps;
};

} // namespace ogfx

#endif // OGFX_MEMORY_INFO_HPP
