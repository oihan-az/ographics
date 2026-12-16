#include <debug.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_physical_device.hpp"
#include "vk_line_rasterization.hpp"

#include <cstring>
#include <stdexcept>
#include <vector>
#include <algorithm>

namespace ogfx
{

PhysicalDevice::PhysicalDevice(const PhysicalDeviceDesc& desc, std::unique_ptr<Impl> impl)
    : m_desc(desc), m_impl(std::make_unique<Impl>())
{
    m_impl->m_physical_device = impl->m_physical_device;
}

PhysicalDevice::~PhysicalDevice() = default;

PhysicalDevice::PhysicalDevice(PhysicalDevice&&) noexcept = default;
PhysicalDevice& PhysicalDevice::operator=(PhysicalDevice&&) noexcept = default;

const PhysicalDeviceDesc& PhysicalDevice::desc() const
{
    const auto format_version = [](uint32_t version)
    {
        return std::to_string(VK_VERSION_MAJOR(version)) + "." + std::to_string(VK_VERSION_MINOR(version)) + "." +
               std::to_string(VK_VERSION_PATCH(version));
    };

    const auto format_hex = [](uint32_t value)
    {
        std::stringstream stream;
        stream << std::hex << std::uppercase << value;
        return stream.str();
    };

    const auto vendor_name = [](uint32_t vendor_id) -> std::string
    {
        switch (vendor_id)
        {
        case 0x10DE:
            return "NVIDIA";

        case 0x1002:
            return "AMD";

        case 0x8086:
            return "Intel";

        default:
            return "Unknown";
        }
    };

    OGFX_LOG("Physical device:");
    OGFX_LOG("  Name: " + m_desc.name);
    OGFX_LOG("  Vendor: " + vendor_name(m_desc.vendor_id) + " (0x" + format_hex(m_desc.vendor_id) + ")");
    OGFX_LOG("  Device ID: 0x" + format_hex(m_desc.device_id));
    OGFX_LOG("  API Version: " + format_version(m_desc.api_version));
    OGFX_LOG("  Driver Version: " + format_version(m_desc.driver_version));

    return m_desc;
}

QueueFamilyIndices PhysicalDevice::find_queue_families(const Surface* surface) const
{
    QueueFamilyIndices indices;

    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(m_impl->m_physical_device, &queue_family_count, nullptr);

    std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
    vkGetPhysicalDeviceQueueFamilyProperties(m_impl->m_physical_device, &queue_family_count, queue_families.data());

    // Get queue family indeces
    // Prefer dedicated over shared queues
    for (uint32_t i = 0; i < queue_family_count; ++i)
    {
        const VkQueueFlags flags = queue_families[i].queueFlags;
        const bool graphics = (flags & VK_QUEUE_GRAPHICS_BIT) != 0;
        const bool compute = (flags & VK_QUEUE_COMPUTE_BIT) != 0;
        const bool transfer = (flags & VK_QUEUE_TRANSFER_BIT) != 0;

        // Graphics
        if (graphics && !indices.graphics_family.has_value())
        {
            indices.graphics_family = i;
        }

        // Compute
        if (compute)
        {
            const bool dedicated_compute = !graphics;

            if (!indices.compute_family.has_value() || dedicated_compute)
            {
                indices.compute_family = i;
            }
        }

        // Transfer
        if (transfer)
        {
            const bool dedicated_transfer = !graphics && !compute;

            if (!indices.transfer_family.has_value() || dedicated_transfer)
            {
                indices.transfer_family = i;
            }
        }

        // Present
        if (surface != nullptr)
        {
            VkBool32 present_support = VK_FALSE;

            vkGetPhysicalDeviceSurfaceSupportKHR(m_impl->m_physical_device, i, vulkan::VulkanAccess::surface(*surface),
                                                 &present_support);

            if (present_support && !indices.present_family.has_value())
            {
                indices.present_family = i;
            }
        }
    }

    return indices;
}

TimestampProperties PhysicalDevice::timestamp_properties(uint32_t queue_family_index) const
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_impl->m_physical_device, &properties);

    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(m_impl->m_physical_device, &queue_family_count, nullptr);

    std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
    vkGetPhysicalDeviceQueueFamilyProperties(m_impl->m_physical_device, &queue_family_count, queue_families.data());

    if (queue_family_index >= queue_family_count)
    {
        OGFX_LOG_ERROR("Invalid queue family index");
        throw std::out_of_range("Invalid queue family index");
    }

    TimestampProperties timestamp_properties{};
    timestamp_properties.period_ns = properties.limits.timestampPeriod;
    timestamp_properties.valid_bits = queue_families[queue_family_index].timestampValidBits;
    return timestamp_properties;
}

bool PhysicalDevice::supports_non_solid_fill() const
{
    VkPhysicalDeviceFeatures features{};
    vkGetPhysicalDeviceFeatures(m_impl->m_physical_device, &features);
    return features.fillModeNonSolid == VK_TRUE;
}

bool PhysicalDevice::supports_smooth_lines() const
{
    return smooth_line_extension(m_impl->m_physical_device) != nullptr;
}

MemoryInfo PhysicalDevice::memory_info() const
{
    const VkPhysicalDevice physical_device = vulkan::VulkanAccess::physical_device(*this);

    MemoryInfo result{};

    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget_properties{};
    budget_properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;

    VkPhysicalDeviceMemoryProperties2 memory_properties{};
    memory_properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
    memory_properties.pNext = &budget_properties;

    vkGetPhysicalDeviceMemoryProperties2(physical_device, &memory_properties);

    const auto& properties = memory_properties.memoryProperties;
    result.heaps.reserve(properties.memoryHeapCount);
    for (uint32_t i = 0; i < properties.memoryHeapCount; ++i)
    {
        const auto& heap = properties.memoryHeaps[i];

        MemoryHeapInfo info{};

        info.index = i;
        info.size = heap.size;

        info.device_local = (heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0;
        info.usage = budget_properties.heapUsage[i];
        info.budget = budget_properties.heapBudget[i];

        result.heaps.push_back(info);
    }

    return result;
}

} // namespace ogfx
