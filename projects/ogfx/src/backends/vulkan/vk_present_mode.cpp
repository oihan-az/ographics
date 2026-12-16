#include "vk_present_mode.hpp"

#include <stdexcept>

namespace ogfx
{

VkPresentModeKHR to_vk_present_mode(PresentMode mode)
{
    switch (mode)
    {
    case PresentMode::Immediate:
        return VK_PRESENT_MODE_IMMEDIATE_KHR;

    case PresentMode::FIFO:
        return VK_PRESENT_MODE_FIFO_KHR;

    case PresentMode::Mailbox:
        return VK_PRESENT_MODE_MAILBOX_KHR;

    case PresentMode::Relaxed:
        return VK_PRESENT_MODE_FIFO_RELAXED_KHR;
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}

PresentMode from_vk_present_mode(VkPresentModeKHR mode)
{
    switch (mode)
    {
    case VK_PRESENT_MODE_IMMEDIATE_KHR:
        return PresentMode::Immediate;

    case VK_PRESENT_MODE_FIFO_KHR:
        return PresentMode::FIFO;

    case VK_PRESENT_MODE_MAILBOX_KHR:
        return PresentMode::Mailbox;

    case VK_PRESENT_MODE_FIFO_RELAXED_KHR:
        return PresentMode::Relaxed;

    default:
        throw std::runtime_error("Unknown Vulkan present mode.");
    }
}

} // namespace ogfx
