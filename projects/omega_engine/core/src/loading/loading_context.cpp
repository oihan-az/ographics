#include <omega/core/loading/loading_context.hpp>
#include <omega/core/loading/loading_executor.hpp>

#include <utility>

namespace omega
{

LoadingContext::LoadingContext(LoadingExecutor& executor, std::stop_token stop) : m_executor(executor), m_stop(stop) {}

void LoadingContext::set_status(std::string status)
{
    m_executor.set_status(std::move(status));
}

void LoadingContext::set_progress(float progress)
{
    m_executor.set_progress(progress);
}

void LoadingContext::set_indeterminate(bool enabled)
{
    m_executor.set_indeterminate(enabled);
}

bool LoadingContext::cancellation_requested() const
{
    return m_stop.stop_requested();
}

void LoadingContext::check_cancellation() const
{
    if (cancellation_requested())
        throw Cancelled{};
}

} // namespace omega
