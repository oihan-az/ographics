#ifndef OMEGA_GRAPHICS_ASSET_GPU_SUBMISSION_TRACKER_HPP
#define OMEGA_GRAPHICS_ASSET_GPU_SUBMISSION_TRACKER_HPP

#include <omega/graphics/assets/acquisition/asset_usage_context.hpp>

#include <ogfx/fence.hpp>
#include <ogfx/queue.hpp>
#include <memory>
#include <vector>

namespace omega
{

class GpuSubmissionTracker
{
    struct Submission;

  public:
    class Token
    {
      public:
        bool complete() const noexcept;

      private:
        friend class GpuSubmissionTracker;
        std::shared_ptr<Submission> m_submission;
    };

    explicit GpuSubmissionTracker(const ogfx::Device& device) : m_device(device) {}
    ~GpuSubmissionTracker();
    GpuSubmissionTracker(const GpuSubmissionTracker&) = delete;
    GpuSubmissionTracker& operator=(const GpuSubmissionTracker&) = delete;

    Token submit(ogfx::Queue& queue, ogfx::SubmitDesc desc, AssetUsageContext&& usage);
    void poll();
    void wait(const Token& token);
    void drain();

  private:
    struct Submission
    {
        std::unique_ptr<ogfx::Fence> fence;
        AssetUsageContext usage;
        bool completed = false;
    };
    static void complete(Submission& submission);

    const ogfx::Device& m_device;
    std::vector<std::shared_ptr<Submission>> m_pending;
    std::vector<std::unique_ptr<ogfx::Fence>> m_fences;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_GPU_SUBMISSION_TRACKER_HPP
