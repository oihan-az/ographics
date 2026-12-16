#ifndef OMEGA_CORE_LOADING_STAGE_HPP
#define OMEGA_CORE_LOADING_STAGE_HPP

#include <omega/core/loading/loading_context.hpp>

#include <functional>
#include <string>

namespace omega
{

enum class LoadingThread
{
    Worker,
    Main
};

struct LoadingStage
{
    std::string name;

    float weight = 1.0f;

    LoadingThread thread = LoadingThread::Worker;

    std::function<void(LoadingContext&)> execute;
};

} // namespace omega

#endif // OMEGA_CORE_LOADING_STAGE_HPP
