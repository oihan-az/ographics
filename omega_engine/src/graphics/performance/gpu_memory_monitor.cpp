#include <omega/graphics/performance/gpu_memory_monitor.hpp>

#include <ogfx/physical_device.hpp>

namespace omega
{

void GpuMemoryMonitor::update(const ogfx::PhysicalDevice& physical_device)
{
    const auto now = Clock::now();

    if (m_last_sample && now - *m_last_sample < sampling_interval)
    {
        return;
    }

    m_last_sample = now;

    m_metrics = {};
    m_metrics.gpu = physical_device.memory_info();

    for (const auto& heap : m_metrics.gpu.heaps)
    {
        auto& statistics = heap.device_local ? m_metrics.device_local : m_metrics.non_device_local;
        statistics.size += heap.size;
        statistics.usage += heap.usage;
        statistics.budget += heap.budget;
    }

    GpuMemoryHistorySample sample{};
    sample.device_local = m_metrics.device_local.usage;
    sample.device_local_budget = m_metrics.device_local.budget;

    if (m_history.size() >= history_capacity)
        m_history.pop_front();

    m_history.push_back(sample);
}

} // namespace omega
