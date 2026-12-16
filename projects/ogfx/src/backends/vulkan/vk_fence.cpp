#include <debug.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_fence.hpp"

#include <stdexcept>

namespace ogfx
{

Fence::Fence(const Device& device, bool signaled) : m_impl(std::make_unique<Impl>())
{
    m_impl->m_device = vulkan::VulkanAccess::device(device);

    VkFenceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

    if (signaled)
    {
        create_info.flags |= VK_FENCE_CREATE_SIGNALED_BIT;
    }

    OGFX_LOG("Creating Vulkan fence (" + std::string(signaled ? "signaled" : "unsignaled") + ")");

    if (vkCreateFence(m_impl->m_device, &create_info, nullptr, &m_impl->m_fence) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to create Vulkan fence");
        throw std::runtime_error("Failed to create Vulkan fence.");
    }

    OGFX_LOG("Vulkan fence created");
}

Fence::~Fence()
{
    if (m_impl && m_impl->m_fence != VK_NULL_HANDLE)
    {
        vkDestroyFence(m_impl->m_device, m_impl->m_fence, nullptr);

        OGFX_LOG("Vulkan fence destroyed");
    }
}

Fence::Fence(Fence&&) noexcept = default;

Fence& Fence::operator=(Fence&&) noexcept = default;

bool Fence::is_signaled() const
{
    const VkResult result = vkGetFenceStatus(m_impl->m_device, m_impl->m_fence);
    if (result == VK_SUCCESS)
        return true;
    if (result == VK_NOT_READY)
        return false;
    throw std::runtime_error("Failed to query Vulkan fence.");
}

void Fence::wait()
{
    OGFX_LOG("Waiting for fence");

    if (vkWaitForFences(m_impl->m_device, 1, &m_impl->m_fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to wait for Vulkan fence.");
    }

    OGFX_LOG("Fence signaled");
}

void Fence::reset()
{
    if (vkResetFences(m_impl->m_device, 1, &m_impl->m_fence) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to reset Vulkan fence.");
    }

    OGFX_LOG("Fence reset");
}

} // namespace ogfx
