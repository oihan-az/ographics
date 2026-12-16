#ifndef OGFX_VK_PHYSICAL_DEVICE_HPP
#define OGFX_VK_PHYSICAL_DEVICE_HPP

#include <ogfx/physical_device.hpp>

#include <vulkan/vulkan.h>

namespace ogfx
{

class Surface;

struct PhysicalDevice::Impl
{
    VkPhysicalDevice m_physical_device = VK_NULL_HANDLE;
};

} // namespace ogfx

#endif // OGFX_VK_PHYSICAL_DEVICE_HPP
