#include <omega/graphics/assets/lifetime/gpu_submission_tracker.hpp>

#include <algorithm>
#include <stdexcept>

namespace omega
{
bool GpuSubmissionTracker::Token::complete() const noexcept
{
    return !m_submission || m_submission->completed;
}

GpuSubmissionTracker::~GpuSubmissionTracker()
{
    drain();
}

GpuSubmissionTracker::Token GpuSubmissionTracker::submit(ogfx::Queue& queue, ogfx::SubmitDesc desc,
                                                         AssetUsageContext&& usage)
{
    if (desc.fence || desc.command_buffers.empty())
        throw std::invalid_argument("Tracked submission requires commands and no external fence");

    auto state = std::make_shared<Submission>();
    if (m_fences.empty())
        state->fence = std::make_unique<ogfx::Fence>(m_device, false);
    else
    {
        state->fence = std::move(m_fences.back());
        m_fences.pop_back();
        state->fence->reset();
    }

    state->usage = std::move(usage);
    desc.fence = state->fence.get();

    // Allocate bookkeeping before submitting, never after a successful submit
    m_pending.push_back(state);
    try
    {
        queue.submit(desc);
    }
    catch (...)
    {
        m_pending.pop_back();
        throw;
    }

    Token token;
    token.m_submission = std::move(state);
    return token;
}

void GpuSubmissionTracker::complete(Submission& state)
{
    state.completed = true;
    state.usage = AssetUsageContext{};
}

void GpuSubmissionTracker::poll()
{
    for (auto& state : m_pending)
    {
        if (!state->completed && state->fence->is_signaled())
            complete(*state);
    }

    std::erase_if(m_pending,
                  [this](const auto& state)
                  {
                      if (!state->completed)
                          return false;

                      if (state->fence)
                          m_fences.push_back(std::move(state->fence));

                      return true;
                  });
}

void GpuSubmissionTracker::wait(const Token& token)
{
    if (!token.complete())
    {
        token.m_submission->fence->wait();
        complete(*token.m_submission);
    }

    poll();
}

void GpuSubmissionTracker::drain()
{
    for (auto& state : m_pending)
    {
        if (!state->completed)
        {
            state->fence->wait();
            complete(*state);
        }
    }

    for (auto& state : m_pending)
        state->fence.reset();

    m_pending.clear();
}
} // namespace omega
