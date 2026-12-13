#ifndef OMEGA_GRAPHICS_ASSET_GPU_UPLOAD_MANAGER_HPP
#define OMEGA_GRAPHICS_ASSET_GPU_UPLOAD_MANAGER_HPP

#include <omega/graphics/assets/lifetime/gpu_submission_tracker.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/command_pool.hpp>
#include <ogfx/device.hpp>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <stdexcept>

namespace omega
{

class StagingBudgetDeferred : public std::runtime_error
{
  public: using std::runtime_error::runtime_error;
};

class GpuUploadManager
{
  public:
    struct StagingSlice
    {
        ogfx::Buffer* buffer = nullptr;
        uint64_t offset = 0;
        uint64_t size = 0;
    };

    struct Batch
    {
        ogfx::CommandBuffer& commands;
        AssetUsageContext& usage;
        StagingSlice stage(std::span<const std::byte> bytes, uint64_t alignment = 4);
        void copy_buffer(std::span<const std::byte> bytes, ogfx::Buffer& destination, uint64_t offset, const ogfx::MemoryBarrierInfo& barrier);

      private:
        friend class GpuUploadManager;
        Batch(GpuUploadManager& owner, ogfx::CommandBuffer& cmd, AssetUsageContext& ctx)
            : commands(cmd), usage(ctx), m_owner(owner) {}

        GpuUploadManager& m_owner;
    };

    GpuUploadManager(const ogfx::PhysicalDevice&, ogfx::Device&, GpuSubmissionTracker&,
                     uint32_t contexts = 8, uint64_t page_size = 8ull * 1024 * 1024,
                     uint64_t staging_limit = 256ull  * 1024 * 1024);
    ~GpuUploadManager();

    Batch* begin();
    GpuSubmissionTracker::Token submit();
    void cancel();
    void drain();
    uint64_t committed_bytes() const;

  private:
    struct Page
    {
        std::unique_ptr<ogfx::Buffer> buffer;
        std::byte* mapped = nullptr;
        uint64_t cursor = 0;
    };

    struct Slot
    {
        std::unique_ptr<ogfx::CommandPool> pool;
        std::unique_ptr<ogfx::CommandBuffer> commands;
        std::vector<Page> pages;
        AssetUsageContext usage;
        GpuSubmissionTracker::Token token;
    };

    StagingSlice stage(std::span<const std::byte>, uint64_t alignment, uint64_t padded_size);
    void trim_idle_pages();

    const ogfx::PhysicalDevice& m_physical;
    ogfx::Device& m_device;
    GpuSubmissionTracker& m_tracker;
    uint64_t m_page_size;
    uint64_t m_limit;
    std::vector<Slot> m_slots;
    Slot* m_active = nullptr;
    std::unique_ptr<Batch> m_batch;
};

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_GPU_UPLOAD_MANAGER_HPP
