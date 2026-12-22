#include <debug.hpp>
#include <ogfx/enum_string.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_swapchain.hpp"
#include "vk_format.hpp"
#include "vk_present_mode.hpp"
#include "vk_image_usage.hpp"
#include "vk_image.hpp"

#include <stdexcept>
#include <algorithm>
#include <vector>

namespace ogfx
{

struct SwapchainSupportDetails
{
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> present_modes;
};

SwapchainSupportDetails query_swapchain_support(VkPhysicalDevice physical_device, VkSurfaceKHR surface)
{
    SwapchainSupportDetails details;

    // Capabilities
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &details.capabilities);

    // Formats
    uint32_t format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, nullptr);

    if (format_count > 0)
    {
        details.formats.resize(format_count);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, details.formats.data());
    }

    // Present mode
    uint32_t present_mode_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, nullptr);

    if (present_mode_count > 0)
    {
        details.present_modes.resize(present_mode_count);

        vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count,
                                                  details.present_modes.data());
    }

    return details;
}

VkSurfaceFormatKHR choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats, Format requested_format)
{
    const VkFormat requested = to_vk_format(requested_format);

    for (const auto& format : formats)
    {
        const Format available_format = from_vk_format(format.format);

        if (format.format == requested && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            OGFX_LOG("Surface format: requested " + to_string_enum(requested_format) + ", selected " +
                     to_string_enum(available_format));

            return format;
        }
    }

    const VkSurfaceFormatKHR available_surface_format = formats.front();
    const VkFormat available = available_surface_format.format;
    const Format available_format = from_vk_format(available);

    OGFX_LOG("Surface format: requested " + to_string_enum(requested_format) + ", selected fallback " +
             to_string_enum(available_format));

    return available_surface_format;
}

VkPresentModeKHR choose_present_mode(const std::vector<VkPresentModeKHR>& modes, PresentMode requested_mode)
{
    const VkPresentModeKHR requested = to_vk_present_mode(requested_mode);

    for (VkPresentModeKHR mode : modes)
    {
        const PresentMode available_mode = from_vk_present_mode(mode);

        if (mode == requested)
        {
            OGFX_LOG("Present mode: requested " + to_string_enum(requested_mode) + ", selected mode " +
                     to_string_enum(available_mode));

            return mode;
        }
    }

    VkPresentModeKHR available = VK_PRESENT_MODE_FIFO_KHR;
    const PresentMode available_mode = from_vk_present_mode(available);

    OGFX_LOG("Present mode: requested " + to_string_enum(requested_mode) + ", selected fallback " +
             to_string_enum(available_mode));

    return available;
}

VkExtent2D choose_extent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t width, uint32_t height)
{
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
    {
        OGFX_LOG("Swapchain extent: requested " + std::to_string(width) + "x" + std::to_string(height) + ", selected " +
                 std::to_string(capabilities.currentExtent.width) + "x" +
                 std::to_string(capabilities.currentExtent.height));

        return capabilities.currentExtent;
    }

    VkExtent2D extent{width, height};
    extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

    OGFX_LOG("Swapchain extent: requested " + std::to_string(width) + "x" + std::to_string(height) + ", selected " +
             std::to_string(extent.width) + "x" + std::to_string(extent.height));

    return extent;
}

Swapchain::Swapchain(const PhysicalDevice& physical_device, const Device& device, const Surface& surface,
                     const SwapchainDesc& desc)
    : m_impl(std::make_unique<Impl>()), m_physical_device(physical_device), m_device(device), m_desc(desc)
{
    m_impl->m_physical_device = vulkan::VulkanAccess::physical_device(physical_device);
    m_impl->m_device = vulkan::VulkanAccess::device(device);
    m_impl->m_surface = vulkan::VulkanAccess::surface(surface);

    create();
}

Swapchain::~Swapchain()
{
    if (m_impl && m_impl->m_swapchain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(m_impl->m_device, m_impl->m_swapchain, nullptr);
        OGFX_LOG("Vulkan swapchain destroyed");
    }
}

void Swapchain::create()
{
    const VkPhysicalDevice vk_physical_device = m_impl->m_physical_device;
    const VkDevice vk_device = m_impl->m_device;
    const VkSurfaceKHR vk_surface = m_impl->m_surface;

    OGFX_LOG("Creating Vulkan swapchain");

    const SwapchainSupportDetails support = query_swapchain_support(vk_physical_device, vk_surface);
    const VkSurfaceFormatKHR surface_format = choose_surface_format(support.formats, m_desc.format);
    const VkPresentModeKHR present_mode = choose_present_mode(support.present_modes, m_desc.present_mode);
    const VkExtent2D extent = choose_extent(support.capabilities, m_desc.width, m_desc.height);

    uint32_t image_count = std::max(m_desc.image_count, support.capabilities.minImageCount);
    if (support.capabilities.maxImageCount > 0)
    {
        image_count = std::min(image_count, support.capabilities.maxImageCount);
    }

    VkSwapchainKHR old_swapchain = m_impl->m_swapchain;

    VkSwapchainCreateInfoKHR create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface = vk_surface;
    create_info.minImageCount = image_count;
    create_info.imageFormat = surface_format.format;
    create_info.imageColorSpace = surface_format.colorSpace;
    create_info.imageExtent = extent;
    create_info.imageArrayLayers = 1;
    m_supports_readback = (support.capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0;
    create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (m_supports_readback)
        create_info.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    create_info.preTransform = support.capabilities.currentTransform;
    create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode = present_mode;
    create_info.clipped = VK_TRUE;
    create_info.oldSwapchain = old_swapchain;

    if (vkCreateSwapchainKHR(vk_device, &create_info, nullptr, &m_impl->m_swapchain) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to create Vulkan swapchain");
        throw std::runtime_error("Failed to create Vulkan swapchain.");
    }

    m_image_views.clear();
    m_images.clear();

    if (old_swapchain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(vk_device, old_swapchain, nullptr);
    }

    m_impl->m_device = vk_device;

    // Images
    uint32_t actual_image_count = 0;
    {
        if (vkGetSwapchainImagesKHR(vk_device, m_impl->m_swapchain, &actual_image_count, nullptr) != VK_SUCCESS)
        {
            OGFX_LOG_ERROR("Failed to query Vulkan swapchain images");
            throw std::runtime_error("Failed to query Vulkan swapchain images.");
        }

        std::vector<VkImage> vk_images(actual_image_count);

        if (vkGetSwapchainImagesKHR(vk_device, m_impl->m_swapchain, &actual_image_count, vk_images.data()) !=
            VK_SUCCESS)
        {
            OGFX_LOG_ERROR("Failed to retrieve Vulkan swapchain images");
            throw std::runtime_error("Failed to retrieve Vulkan swapchain images.");
        }

        m_images.clear();
        m_images.reserve(actual_image_count);

        for (VkImage vk_image : vk_images)
        {
            // Swapchain images are externally created and owned by the swapchain
            // Image only wraps the native handle and stores its resource properties
            ImageDesc desc;
            desc.width = extent.width;
            desc.height = extent.height;
            desc.mip_levels = 1;
            desc.array_layers = 1;
            desc.format = from_vk_format(surface_format.format);
            desc.usage = from_vk_image_usage(create_info.imageUsage);
            desc.owned = false; // The VkImage is owned by the swapchain

            Image image(m_physical_device, m_device, desc);
            vulkan::VulkanAccess::set_image(image, vk_image);

            m_images.emplace_back(std::move(image));
        }
    }

    // Image views
    {
        m_image_views.clear();
        for (Image& image : m_images)
        {
            ImageViewDesc desc;
            desc.image = &image;

            ImageView image_view(desc);
            m_image_views.emplace_back(std::move(image_view));
        }
    }

    OGFX_LOG("Vulkan swapchain created with " + std::to_string(actual_image_count) + " image(s)");
}

AcquireResult Swapchain::acquire_next_image(Semaphore& signal_semaphore)
{
    uint32_t image_index = 0;
    VkResult result =
        vkAcquireNextImageKHR(m_impl->m_device, m_impl->m_swapchain, UINT64_MAX,
                              vulkan::VulkanAccess::semaphore(signal_semaphore), VK_NULL_HANDLE, &image_index);

    switch (result)
    {
    case VK_SUCCESS:
        OGFX_LOG("Acquired Vulkan swapchain image [" + std::to_string(image_index) + "]");
        return {PresentResult::Success, image_index};

    case VK_SUBOPTIMAL_KHR:
        OGFX_LOG("Acquired suboptimal Vulkan swapchain image [" + std::to_string(image_index) + "]");
        return {PresentResult::Suboptimal, image_index};

    case VK_ERROR_OUT_OF_DATE_KHR:
        OGFX_LOG("Vulkan swapchain is out of date");
        return {PresentResult::OutOfDate, 0};

    default:
        OGFX_LOG_ERROR("Failed to acquire Vulkan swapchain image");
        throw std::runtime_error("Failed to acquire Vulkan swapchain image.");
    }
}

void Swapchain::recreate(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0)
        return;

    m_desc.width = width;
    m_desc.height = height;

    create();
}

} // namespace ogfx
