#ifndef OMEGA_GPU_MEMORY_MONITOR_HPP
#define OMEGA_GPU_MEMORY_MONITOR_HPP

#include <ogfx/memory_info.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>

namespace ogfx
{
class PhysicalDevice;
} // namespace ogfx

namespace omega
{

struct MemoryHeapStatistics
{
    uint64_t size = 0;
    uint64_t usage = 0;
    uint64_t budget = 0;
};

struct GpuMemoryMetrics
{
    ogfx::MemoryInfo gpu;

    MemoryHeapStatistics device_local;
    MemoryHeapStatistics non_device_local;
};

struct GpuMemoryHistorySample
{
    std::optional<uint64_t> device_local;
    std::optional<uint64_t> device_local_budget;
};

class GpuMemoryMonitor
{
  public:
    static constexpr std::size_t history_capacity = 240;
    static constexpr auto sampling_interval = std::chrono::milliseconds(250);

    void update(const ogfx::PhysicalDevice& physical_device);

    const GpuMemoryMetrics& metrics() const
    {
        return m_metrics;
    }

    const std::deque<GpuMemoryHistorySample>& history() const
    {
        return m_history;
    }

  private:
    using Clock = std::chrono::steady_clock;

    std::optional<Clock::time_point> m_last_sample;

    GpuMemoryMetrics m_metrics{};

    std::deque<GpuMemoryHistorySample> m_history;
};

} // namespace omega

#endif // OMEGA_GPU_MEMORY_MONITOR_HPP