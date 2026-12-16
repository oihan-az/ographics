#ifndef OMEGA_CORE_LOADING_SNAPSHOT_HPP
#define OMEGA_CORE_LOADING_SNAPSHOT_HPP

#include <cstddef>
#include <string>

namespace omega
{

enum class LoadingState
{
    Idle,
    Running,
    Completed,
    Failed,
    Cancelled
};

struct LoadingSnapshot
{
    LoadingState state = LoadingState::Idle;

    std::string stage_name;
    std::string status;
    std::string error;

    std::size_t stage_index = 0;
    std::size_t stage_count = 0;

    float stage_progress = 0.0f;
    float total_progress = 0.0f;

    bool indeterminate = false;
};

} // namespace omega

#endif // OMEGA_CORE_LOADING_SNAPSHOT_HPP
