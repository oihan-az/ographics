#include <debug.hpp>
#include <ogfx/enum_string.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_image_view.hpp"
#include "vk_image_view_type.hpp"
#include "vk_format.hpp"
#include "vk_image_aspect.hpp"

namespace ogfx
{

ImageView::ImageView(const ImageViewDesc& desc) : m_impl(std::make_unique<Impl>())
{
    const VkDevice device = vulkan::VulkanAccess::image_device(*desc.image);
    const VkImage vk_image = vulkan::VulkanAccess::image(*desc.image);
    const VkFormat format = to_vk_format(desc.image->format());

    OGFX_LOG("Creating Vulkan image view:");
    OGFX_LOG("  Type: " + to_string_enum(desc.type));
    OGFX_LOG("  Aspect: " + to_string_bitmask(desc.aspect));
    OGFX_LOG("  Format: " + to_string_enum(desc.image->format()));
    OGFX_LOG("  Base mip level: " + std::to_string(desc.base_mip_level));
    OGFX_LOG("  Mip level count: " + std::to_string(desc.mip_level_count));
    OGFX_LOG("  Base array layer: " + std::to_string(desc.base_array_layer));
    OGFX_LOG("  Array layer count: " + std::to_string(desc.array_layer_count));

    VkImageViewCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    create_info.image = vk_image;
    create_info.viewType = to_vk_image_view_type(desc.type);
    create_info.format = format;

    create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    create_info.subresourceRange.aspectMask = to_vk_image_aspect(desc.aspect);

    create_info.subresourceRange.baseMipLevel = desc.base_mip_level;
    create_info.subresourceRange.levelCount = desc.mip_level_count;

    create_info.subresourceRange.baseArrayLayer = desc.base_array_layer;
    create_info.subresourceRange.layerCount = desc.array_layer_count;

    OGFX_LOG("Creating Vulkan image view");

    if (vkCreateImageView(device, &create_info, nullptr, &m_impl->m_image_view) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to create Vulkan image view");
        throw std::runtime_error("Failed to create Vulkan image view.");
    }

    OGFX_LOG("Vulkan image view created");

    m_impl->m_device = device;
}

ImageView::~ImageView()
{
    if (m_impl && m_impl->m_image_view != VK_NULL_HANDLE)
    {
        vkDestroyImageView(m_impl->m_device, m_impl->m_image_view, nullptr);

        OGFX_LOG("Vulkan image view destroyed");
    }
}

ImageView::ImageView(ImageView&&) noexcept = default;

ImageView& ImageView::operator=(ImageView&&) noexcept = default;

} // namespace ogfx
