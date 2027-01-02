#ifndef OGFX_DEVICE_HPP
#define OGFX_DEVICE_HPP

#include <ogfx/enum_flags.hpp>
#include <ogfx/queue.hpp>

#include <memory>
#include <array>
#include <cstdint>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class PhysicalDevice;
class Surface;

struct ResourceLimits
{
    uint32_t max_bound_resource_sets = 0;

    uint32_t max_per_stage_sampled_images = 0;
    uint32_t max_resource_set_sampled_images = 0;

    uint32_t max_draw_indirect_count = 0;
    uint32_t max_storage_buffer_range = 0;
    uint32_t max_per_stage_resources = 0;
};

enum class QueueType
{
    Transfer,
    Graphics,
    Compute,
    Present,
    Count
};

constexpr size_t to_index(QueueType type)
{
    return static_cast<size_t>(type);
}

OGFX_BITMASK_ENUM(DeviceQueue, uint32_t, None = 0, Transfer = 1 << 0, Graphics = 1 << 1, Compute = 1 << 2,
                  Present = 1 << 3);

OGFX_BITMASK_ENUM(DeviceFeature, uint32_t, None = 0, MultiDrawIndirect = 1 << 0, DrawIndirectFirstInstance = 1 << 1,
                  SamplerAnisotropy = 1 << 2, RayTracing = 1 << 3, DescriptorIndexing = 1 << 4, NonSolidFill = 1 << 5,
                  SmoothLines = 1 << 6);

struct DeviceDesc
{
    DeviceQueue queues = DeviceQueue::Transfer | DeviceQueue::Graphics | DeviceQueue::Compute | DeviceQueue::Present;
    DeviceFeature features = DeviceFeature::None;
};

class Device
{
  public:
    explicit Device(const PhysicalDevice& physical_device, const DeviceDesc& desc, const Surface* surface = nullptr);
    ~Device();

    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    Device(Device&&) noexcept;
    Device& operator=(Device&&) noexcept;

    void wait_idle();

    const ResourceLimits& resource_limits() const { return m_resource_limits; }

    DeviceFeature enabled_features() const { return m_enabled_features; }

    [[nodiscard]] Queue& queue(QueueType type) { return m_queues[to_index(type)]; }

    [[nodiscard]] const Queue& queue(QueueType type) const { return m_queues[to_index(type)]; }

    [[nodiscard]] size_t queue_index(QueueType type) const { return to_index(type); }

  private:
    friend class vulkan::VulkanAccess;

    std::array<Queue, to_index(QueueType::Count)> m_queues;
    DeviceFeature m_enabled_features = DeviceFeature::None;
    ResourceLimits m_resource_limits{};

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_DEVICE_HPP
