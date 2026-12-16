#ifndef OMEGA_CORE_LOADING_EXECUTOR_HPP
#define OMEGA_CORE_LOADING_EXECUTOR_HPP

#include <omega/core/loading/loading_sequence.hpp>
#include <omega/core/loading/loading_snapshot.hpp>

#include <condition_variable>
#include <exception>
#include <mutex>
#include <stop_token>
#include <thread>

namespace omega
{

class LoadingExecutor
{
  public:
    LoadingExecutor();
    ~LoadingExecutor();

    LoadingExecutor(const LoadingExecutor&) = delete;
    LoadingExecutor& operator=(const LoadingExecutor&) = delete;

    void start(LoadingSequence sequence);
    void update();
    void request_cancellation();

    void wait();

    [[nodiscard]] LoadingSnapshot snapshot() const;

    [[nodiscard]] bool is_running() const;
    [[nodiscard]] bool is_completed() const;
    [[nodiscard]] bool has_failed() const;

    void rethrow_if_failed() const;

  private:
    friend class LoadingContext;

    void require_owner_thread() const;

    void run(std::stop_token stop);

    void run_main_stage(const LoadingStage& stage, std::stop_token stop);
    void execute_stage(const LoadingStage& stage, std::stop_token stop);

    void set_status(std::string status);
    void set_progress(float progress);
    void set_indeterminate(bool enabled);

    void update_total_progress_locked();

    void finish(LoadingState state, std::exception_ptr error = {});

    const std::thread::id m_owner_thread;

    mutable std::mutex m_mutex;
    std::condition_variable m_condition;

    std::stop_source m_stop;

    LoadingSequence m_sequence;
    LoadingSnapshot m_snapshot;

    std::exception_ptr m_error;

    // Progress tracking

    double m_total_weight = 0.0;
    double m_completed_weight = 0.0;
    double m_stage_weight = 0.0;

    // Main-thread stage dispatch

    const LoadingStage* m_pending_main_stage = nullptr;

    bool m_main_stage_running = false;
    bool m_main_stage_done = false;

    std::exception_ptr m_main_stage_error;

    // Keep the worker last so it is destroyed before
    // synchronization objects and shared state

    std::jthread m_worker;
};

} // namespace omega

#endif // OMEGA_CORE_LOADING_EXECUTOR_HPP