#ifndef OGFX_VK_LINE_RASTERIZATION_HPP
#define OGFX_VK_LINE_RASTERIZATION_HPP

#include <vulkan/vulkan.h>

#include <cstring>
#include <vector>

namespace ogfx
{

// The KHR and EXT variants share the same feature and pipeline state structures
inline const char* smooth_line_extension(VkPhysicalDevice physical_device)
{
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &count, nullptr) != VK_SUCCESS)
        return nullptr;

    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &count, extensions.data()) != VK_SUCCESS)
        return nullptr;
    extensions.resize(count);

    const char* extension = nullptr;
    for (const auto& entry : extensions)
    {
        if (std::strcmp(entry.extensionName, "VK_KHR_line_rasterization") == 0)
        {
            extension = "VK_KHR_line_rasterization";
            break;
        }
        if (std::strcmp(entry.extensionName, VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME) == 0)
            extension = VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME;
    }
    if (!extension)
        return nullptr;

    VkPhysicalDeviceLineRasterizationFeaturesEXT line_features{};
    line_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &line_features;
    vkGetPhysicalDeviceFeatures2(physical_device, &features);
    return line_features.smoothLines == VK_TRUE ? extension : nullptr;
}

} // namespace ogfx

#endif // OGFX_VK_LINE_RASTERIZATION_HPP
