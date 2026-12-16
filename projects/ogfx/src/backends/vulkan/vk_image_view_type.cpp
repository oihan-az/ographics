#include "vk_image_view_type.hpp"

namespace ogfx
{

VkImageViewType to_vk_image_view_type(ImageViewType type)
{
    switch (type)
    {
    case ImageViewType::View1D:
        return VK_IMAGE_VIEW_TYPE_1D;

    case ImageViewType::View2D:
        return VK_IMAGE_VIEW_TYPE_2D;

    case ImageViewType::View3D:
        return VK_IMAGE_VIEW_TYPE_3D;

    case ImageViewType::View1DArray:
        return VK_IMAGE_VIEW_TYPE_1D_ARRAY;

    case ImageViewType::View2DArray:
        return VK_IMAGE_VIEW_TYPE_2D_ARRAY;

    case ImageViewType::Cube:
        return VK_IMAGE_VIEW_TYPE_CUBE;

    case ImageViewType::CubeArray:
        return VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;

    case ImageViewType::Undefined:
    default:
        return VK_IMAGE_VIEW_TYPE_2D;
    }
}

ImageViewType from_vk_image_view_type(VkImageViewType type)
{
    switch (type)
    {
    case VK_IMAGE_VIEW_TYPE_1D:
        return ImageViewType::View1D;

    case VK_IMAGE_VIEW_TYPE_2D:
        return ImageViewType::View2D;

    case VK_IMAGE_VIEW_TYPE_3D:
        return ImageViewType::View3D;

    case VK_IMAGE_VIEW_TYPE_1D_ARRAY:
        return ImageViewType::View1DArray;

    case VK_IMAGE_VIEW_TYPE_2D_ARRAY:
        return ImageViewType::View2DArray;

    case VK_IMAGE_VIEW_TYPE_CUBE:
        return ImageViewType::Cube;

    case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY:
        return ImageViewType::CubeArray;

    default:
        return ImageViewType::Undefined;
    }
}

} // namespace ogfx
