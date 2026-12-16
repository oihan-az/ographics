#include <omega/core/loading/loading_executor.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace omega
{

LoadingExecutor::LoadingExecutor() : m_owner_thread(std::this_thread::get_id()) {}

LoadingExecutor::~LoadingExecutor()
{
    request_cancellation();

    if (m_worker.joinable())
        m_worker.join();
}

void LoadingExecutor::require_owner_thread() const
{
    if (std::this_thread::get_id() != m_owner_thread)
    {
        throw std::logic_error("LoadingExecutor operation requires the owner thread");
    }
}

void LoadingExecutor::start(LoadingSequence sequence)
{
    require_owner_thread();

    {
        std::lock_guard lock(m_mutex);

        if (m_snapshot.state != LoadingState::Idle)
        {
            throw std::logic_error("LoadingExecutor has already been started");
        }

        m_sequence = std::move(sequence);

        m_snapshot.stage_count = m_sequence.stages().size();

        for (const auto& stage : m_sequence.stages())
        {
            m_total_weight += stage.weight;
        }

        m_snapshot.state = LoadingState::Running;
        m_snapshot.status = "Starting...";
        m_snapshot.indeterminate = true;
    }

    try
    {
        // Both worker and main-thread callbacks use
        // the same cancellation source

        m_worker = std::jthread([this] { run(m_stop.get_token()); });
    }
    catch (...)
    {
        finish(LoadingState::Failed, std::current_exception());

        throw;
    }
}

void LoadingExecutor::update()
{
    require_owner_thread();

    const LoadingStage* stage = nullptr;

    {
        std::lock_guard lock(m_mutex);

        if (!m_pending_main_stage || m_stop.stop_requested())
            return;

        stage = std::exchange(m_pending_main_stage, nullptr);

        m_main_stage_running = true;
    }

    std::exception_ptr error;

    // Never execute user callbacks while holding
    // the shared-state mutex

    try
    {
        execute_stage(*stage, m_stop.get_token());
    }
    catch (...)
    {
        error = std::current_exception();
    }

    {
        std::lock_guard lock(m_mutex);

        m_main_stage_error = error;

        m_main_stage_running = false;
        m_main_stage_done = true;
    }

    m_condition.notify_all();
}

void LoadingExecutor::request_cancellation()
{
    m_stop.request_stop();

    // Synchronize notification with the predicate check

    {
        std::lock_guard lock(m_mutex);
    }

    m_condition.notify_all();
}

void LoadingExecutor::wait()
{
    require_owner_thread();

    while (true)
    {
        {
            std::unique_lock lock(m_mutex);

            if (m_main_stage_running)
            {
                throw std::logic_error("Cannot wait from a main-thread loading stage");
            }

            m_condition.wait(lock,
                             [this]
                             {
                                 return m_snapshot.state != LoadingState::Running ||
                                        (m_pending_main_stage && !m_stop.stop_requested());
                             });

            if (m_snapshot.state != LoadingState::Running)
                break;
        }

        update();
    }

    if (m_worker.joinable())
        m_worker.join();
}

LoadingSnapshot LoadingExecutor::snapshot() const
{
    std::lock_guard lock(m_mutex);

    return m_snapshot;
}

bool LoadingExecutor::is_running() const
{
    std::lock_guard lock(m_mutex);

    return m_snapshot.state == LoadingState::Running;
}

bool LoadingExecutor::is_completed() const
{
    std::lock_guard lock(m_mutex);

    return m_snapshot.state == LoadingState::Completed;
}

bool LoadingExecutor::has_failed() const
{
    std::lock_guard lock(m_mutex);

    return m_snapshot.state == LoadingState::Failed;
}

void LoadingExecutor::rethrow_if_failed() const
{
    std::exception_ptr error;

    {
        std::lock_guard lock(m_mutex);

        error = m_error;
    }

    if (error)
        std::rethrow_exception(error);
}

void LoadingExecutor::run(std::stop_token stop)
{
    try
    {
        const auto& stages = m_sequence.stages();

        for (std::size_t i = 0; i < stages.size(); ++i)
        {
            if (stop.stop_requested())
                throw LoadingContext::Cancelled{};

            const LoadingStage& stage = stages[i];

            // Begin stage

            {
                std::lock_guard lock(m_mutex);

                m_snapshot.stage_index = i;

                m_snapshot.stage_name = stage.name;
                m_snapshot.status = stage.name;

                m_snapshot.stage_progress = 0.0f;
                m_snapshot.indeterminate = true;

                m_stage_weight = stage.weight;

                update_total_progress_locked();
            }

            // Execute stage on the requested thread

            if (stage.thread == LoadingThread::Main)
            {
                run_main_stage(stage, stop);
            }
            else
            {
                execute_stage(stage, stop);
            }

            // Complete stage

            {
                std::lock_guard lock(m_mutex);

                m_completed_weight += m_stage_weight;
                m_stage_weight = 0.0;

                m_snapshot.stage_progress = 1.0f;
                m_snapshot.indeterminate = false;

                update_total_progress_locked();
            }
        }

        if (stop.stop_requested())
            throw LoadingContext::Cancelled{};

        finish(LoadingState::Completed);
    }
    catch (const LoadingContext::Cancelled&)
    {
        finish(LoadingState::Cancelled);
    }
    catch (...)
    {
        finish(LoadingState::Failed, std::current_exception());
    }
}

void LoadingExecutor::run_main_stage(const LoadingStage& stage, std::stop_token stop)
{
    std::unique_lock lock(m_mutex);

    if (stop.stop_requested())
        throw LoadingContext::Cancelled{};

    // Publish the stage to the owner thread

    m_pending_main_stage = &stage;

    m_main_stage_done = false;
    m_main_stage_error = {};

    m_condition.notify_all();

    // Wait until the owner thread finishes executing
    // the stage or cancellation is requested

    m_condition.wait(lock,
                     [this, stop]
                     {
                         // If the stage has already started, it must
                         // finish before the worker can terminate

                         return m_main_stage_done || (stop.stop_requested() && !m_main_stage_running);
                     });

    m_pending_main_stage = nullptr;

    if (m_main_stage_error)
        std::rethrow_exception(m_main_stage_error);

    if (stop.stop_requested())
        throw LoadingContext::Cancelled{};
}

void LoadingExecutor::execute_stage(const LoadingStage& stage, std::stop_token stop)
{
    LoadingContext context(*this, stop);

    context.check_cancellation();

    stage.execute(context);

    context.check_cancellation();
}

void LoadingExecutor::set_status(std::string status)
{
    std::lock_guard lock(m_mutex);

    m_snapshot.status = std::move(status);
}

void LoadingExecutor::set_progress(float progress)
{
    if (!std::isfinite(progress))
    {
        throw std::invalid_argument("Loading progress must be finite");
    }

    std::lock_guard lock(m_mutex);

    // Keep progress within [0, 1] and prevent
    // progress from moving backwards

    m_snapshot.stage_progress = std::max(m_snapshot.stage_progress, std::clamp(progress, 0.0f, 1.0f));

    m_snapshot.indeterminate = false;

    update_total_progress_locked();
}

void LoadingExecutor::set_indeterminate(bool enabled)
{
    std::lock_guard lock(m_mutex);

    m_snapshot.indeterminate = enabled;
}

void LoadingExecutor::update_total_progress_locked()
{
    if (m_total_weight > 0.0)
    {
        const double progress = (m_completed_weight + m_stage_weight * m_snapshot.stage_progress) / m_total_weight;

        m_snapshot.total_progress = std::clamp(static_cast<float>(progress), 0.0f, 1.0f);
    }
}

void LoadingExecutor::finish(LoadingState state, std::exception_ptr error)
{
    std::string message;

    if (error)
    {
        try
        {
            std::rethrow_exception(error);
        }
        catch (const std::exception& e)
        {
            message = e.what();
        }
        catch (...)
        {
            message = "Unknown loading error";
        }
    }

    {
        std::lock_guard lock(m_mutex);

        m_error = error;

        m_snapshot.error = std::move(message);
        m_snapshot.state = state;
        m_snapshot.indeterminate = false;

        switch (state)
        {
        case LoadingState::Completed:

            m_snapshot.stage_index = m_snapshot.stage_count;

            m_snapshot.stage_progress = 1.0f;
            m_snapshot.total_progress = 1.0f;

            m_snapshot.status = "Ready";

            break;

        case LoadingState::Cancelled:

            m_snapshot.status = "Cancelled";

            break;

        case LoadingState::Failed:

            m_snapshot.status = "Loading failed";

            break;

        default:
            break;
        }
    }

    m_condition.notify_all();
}

} // namespace omega