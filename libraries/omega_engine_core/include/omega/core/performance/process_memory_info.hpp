#ifndef OMEGA_PROCESS_MEMORY_INFO_HPP
#define OMEGA_PROCESS_MEMORY_INFO_HPP

#include <cstdint>

namespace omega
{

struct ProcessMemoryInfo
{
    bool process_available = false;
    bool system_available = false;

    uint64_t working_set = 0;
    uint64_t peak_working_set = 0;
    uint64_t private_usage = 0;

    uint64_t total_physical = 0;
    uint64_t available_physical = 0;
};

ProcessMemoryInfo query_process_memory();

} // namespace omega

#endif // OMEGA_PROCESS_MEMORY_INFO_HPP
