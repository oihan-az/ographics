#include <omega/core/performance/memory_monitor.hpp>

namespace omega
{

void MemoryMonitor::update()
{
    const auto now = Clock::now();

    if (m_last_sample && now - *m_last_sample < sampling_interval)
        return;

    m_last_sample = now;

    m_metrics = query_process_memory();

    MemoryHistorySample sample{};

    if (m_metrics.process_available)
        sample.ram = m_metrics.working_set;

    if (m_history.size() >= history_capacity)
        m_history.pop_front();

    m_history.push_back(sample);
}

} // namespace omega
