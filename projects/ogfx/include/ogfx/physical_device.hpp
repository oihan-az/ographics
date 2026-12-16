#ifndef OGFX_PHYSICAL_DEVICE_HPP
#define OGFX_PHYSICAL_DEVICE_HPP

#include <ogfx/queue_families.hpp>
#include <ogfx/timestamp_properties.hpp>
#include <ogfx/memory_info.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Surface;

struct PhysicalDeviceDesc
{
    std::string name;

    uint32_t vendor_id = 0;
    uint32_t device_id = 0;

    uint32_t api_version = 0;
    uint32_t driver_version = 0;
};

class PhysicalDevice
{
  private:
    struct Impl;

  public:
    explicit PhysicalDevice(const PhysicalDeviceDesc& desc, std::unique_ptr<Impl> impl);
    ~PhysicalDevice();

    PhysicalDevice(const PhysicalDevice&) = delete;
    PhysicalDevice& operator=(const PhysicalDevice&) = delete;

    PhysicalDevice(PhysicalDevice&&) noexcept;
    PhysicalDevice& operator=(PhysicalDevice&&) noexcept;

    const PhysicalDeviceDesc& desc() const;
    QueueFamilyIndices find_queue_families(const Surface* surface = nullptr) const;

    TimestampProperties timestamp_properties(uint32_t queue_family_index) const;

    MemoryInfo memory_info() const;

    bool supports_non_solid_fill() const;
    bool supports_smooth_lines() const;

  private:
    friend class vulkan::VulkanAccess;

    PhysicalDeviceDesc m_desc;

    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_PHYSICAL_DEVICE_HPP
