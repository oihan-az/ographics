#ifndef OMEGA_MEMORY_MONITOR_HPP
#define OMEGA_MEMORY_MONITOR_HPP

#include <omega/core/performance/process_memory_info.hpp>

#include <chrono>
#include <cstddef>
#include <deque>
#include <optional>

namespace omega
{

struct MemoryHistorySample
{
    std::optional<uint64_t> ram;
};

class MemoryMonitor
{
  public:
    static constexpr std::size_t history_capacity = 240;
    static constexpr auto sampling_interval = std::chrono::milliseconds(250);

    void update();

    const ProcessMemoryInfo& metrics() const
    {
        return m_metrics;
    }

    const std::deque<MemoryHistorySample>& history() const
    {
        return m_history;
    }

  private:
    using Clock = std::chrono::steady_clock;

    std::optional<Clock::time_point> m_last_sample;

    ProcessMemoryInfo m_metrics{};

    std::deque<MemoryHistorySample> m_history;
};

} // namespace omega

#endif // OMEGA_MEMORY_MONITOR_HPP