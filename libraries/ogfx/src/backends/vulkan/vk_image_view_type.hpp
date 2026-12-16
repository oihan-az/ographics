#ifndef OGFX_VK_IMAGE_VIEW_TYPE_HPP
#define OGFX_VK_IMAGE_VIEW_TYPE_HPP

#include <ogfx/image_view_type.hpp>

#include <vulkan/vulkan.h>

namespace ogfx
{

VkImageViewType to_vk_image_view_type(ImageViewType type);
ImageViewType from_vk_image_view_type(VkImageViewType type);

} // namespace ogfx

#endif // OGFX_VK_IMAGE_VIEW_TYPE_HPP
