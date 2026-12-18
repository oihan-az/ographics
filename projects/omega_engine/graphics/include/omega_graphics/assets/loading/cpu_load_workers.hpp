#ifndef OMEGA_GRAPHICS_CPU_LOAD_WORKERS_HPP
#define OMEGA_GRAPHICS_CPU_LOAD_WORKERS_HPP

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace omega::asset_detail
{

class CpuLoadWorkers
{
  public:
    explicit CpuLoadWorkers(unsigned worker_count = default_worker_count());

    ~CpuLoadWorkers();

    CpuLoadWorkers(const CpuLoadWorkers&) = delete;
    CpuLoadWorkers& operator=(const CpuLoadWorkers&) = delete;

    void enqueue(std::function<void()> job);

    void shutdown();

    static unsigned default_worker_count();

  private:
    void run(std::stop_token stop);

    std::mutex m_mutex;
    std::condition_variable_any m_condition;

    std::queue<std::function<void()>> m_jobs;

    // Keep this last so threads are joined before
    // synchronization objects are destroyed
    std::vector<std::jthread> m_workers;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_CPU_LOAD_WORKERS_HPP
