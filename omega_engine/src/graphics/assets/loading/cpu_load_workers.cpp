#include <omega/graphics/assets/loading/cpu_load_workers.hpp>

#include <algorithm>
#include <utility>

namespace omega::asset_detail
{

unsigned CpuLoadWorkers::default_worker_count()
{
    return std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u);
}

CpuLoadWorkers::CpuLoadWorkers(unsigned worker_count)
{
    worker_count = std::max(worker_count, 1u);

    m_workers.reserve(worker_count);

    for (unsigned i = 0; i < worker_count; ++i)
    {
        m_workers.emplace_back([this](std::stop_token stop) { run(stop); });
    }
}

CpuLoadWorkers::~CpuLoadWorkers()
{
    shutdown();
}

void CpuLoadWorkers::enqueue(std::function<void()> job)
{
    {
        std::lock_guard lock(m_mutex);

        m_jobs.push(std::move(job));
    }

    m_condition.notify_one();
}

void CpuLoadWorkers::run(std::stop_token stop)
{
    while (true)
    {
        std::function<void()> job;

        {
            std::unique_lock lock(m_mutex);

            m_condition.wait(lock, stop, [this] { return !m_jobs.empty(); });

            if (m_jobs.empty())
                return;

            job = std::move(m_jobs.front());

            m_jobs.pop();
        }

        // Execute outside the queue lock
        job();
    }
}

void CpuLoadWorkers::shutdown()
{
    for (auto& worker : m_workers)
        worker.request_stop();

    m_condition.notify_all();

    // jthread destruction joins each worker
    // Already queued jobs are drained before exit
    m_workers.clear();
}

} // namespace omega::asset_detail
