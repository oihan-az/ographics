#ifndef OMEGA_CORE_LOADING_CONTEXT_HPP
#define OMEGA_CORE_LOADING_CONTEXT_HPP

#include <stop_token>
#include <string>

namespace omega
{

class LoadingExecutor;

class LoadingContext
{
  public:
    LoadingContext(const LoadingContext&) = delete;
    LoadingContext& operator=(const LoadingContext&) = delete;

    void set_status(std::string status);
    void set_progress(float progress);
    void set_indeterminate(bool enabled);

    [[nodiscard]] bool cancellation_requested() const;

    void check_cancellation() const;

  private:
    friend class LoadingExecutor;

    struct Cancelled
    {
    };

    LoadingContext(LoadingExecutor& executor, std::stop_token stop);

    LoadingExecutor& m_executor;
    std::stop_token m_stop;
};

} // namespace omega

#endif // OMEGA_CORE_LOADING_CONTEXT_HPP
