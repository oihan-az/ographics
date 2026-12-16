#ifndef OMEGA_CORE_LOADING_SEQUENCE_HPP
#define OMEGA_CORE_LOADING_SEQUENCE_HPP

#include <omega/core/loading/loading_stage.hpp>

#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace omega
{

class LoadingSequence
{
  public:
    void add_stage(LoadingStage stage)
    {
        if (stage.name.empty() || !stage.execute || !std::isfinite(stage.weight) || stage.weight <= 0.0f)
        {
            throw std::invalid_argument("Invalid loading stage");
        }

        if (stage.thread != LoadingThread::Worker && stage.thread != LoadingThread::Main)
        {
            throw std::invalid_argument("Invalid loading thread");
        }

        m_stages.push_back(std::move(stage));
    }

    [[nodiscard]] const std::vector<LoadingStage>& stages() const
    {
        return m_stages;
    }

  private:
    std::vector<LoadingStage> m_stages;
};

} // namespace omega

#endif // OMEGA_CORE_LOADING_SEQUENCE_HPP