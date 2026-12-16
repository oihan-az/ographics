#include <omega/core/performance/process_memory_info.hpp>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)

#include <Windows.h>
#include <Psapi.h>

#endif // _WIN32

namespace omega
{

ProcessMemoryInfo query_process_memory()
{
    ProcessMemoryInfo result{};

#ifdef _WIN32

    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);

    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                             sizeof(counters)))
    {
        result.process_available = true;

        result.working_set = counters.WorkingSetSize;
        result.peak_working_set = counters.PeakWorkingSetSize;
        result.private_usage = counters.PrivateUsage;
    }

    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);

    if (GlobalMemoryStatusEx(&status))
    {
        result.system_available = true;

        result.total_physical = status.ullTotalPhys;
        result.available_physical = status.ullAvailPhys;
    }

#endif // _WIN32

    return result;
}

} // namespace omega
