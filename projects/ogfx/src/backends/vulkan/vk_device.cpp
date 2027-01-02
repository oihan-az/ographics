#include <debug.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_device.hpp"
#include "vk_line_rasterization.hpp"
#include "vk_device_functions.hpp"

#include <stdexcept>
#include <vector>
#include <set>

namespace ogfx
{

static ResourceLimits get_resource_limits(const VkPhysicalDeviceLimits& limits)
{
    ResourceLimits result{};

    result.max_bound_resource_sets = limits.maxBoundDescriptorSets;
    result.max_per_stage_sampled_images = limits.maxPerStageDescriptorSampledImages;
    result.max_resource_set_sampled_images = limits.maxDescriptorSetSampledImages;

    result.max_draw_indirect_count = limits.maxDrawIndirectCount;
    result.max_storage_buffer_range = limits.maxStorageBufferRange;
    result.max_per_stage_resources = limits.maxPerStageResources;

    return result;
}

void check_device_features_support(VkPhysicalDevice physical_device, const VkPhysicalDeviceProperties& properties,
                                   ogfx::DeviceFeature features)
{
    const bool request_multi_draw_indirect = ogfx::has_flag(features, ogfx::DeviceFeature::MultiDrawIndirect);
    const bool request_draw_indirect_first_instance =
        ogfx::has_flag(features, ogfx::DeviceFeature::DrawIndirectFirstInstance);
    const bool request_sampler_anisotropy = ogfx::has_flag(features, ogfx::DeviceFeature::SamplerAnisotropy);
    const bool request_ray_tracing = ogfx::has_flag(features, ogfx::DeviceFeature::RayTracing);
    const bool request_descriptor_indexing = ogfx::has_flag(features, ogfx::DeviceFeature::DescriptorIndexing);

    const bool request_non_solid_fill = ogfx::has_flag(features, ogfx::DeviceFeature::NonSolidFill);

    // Vulkan 1.0 features
    if (request_multi_draw_indirect || request_draw_indirect_first_instance || request_sampler_anisotropy ||
        request_non_solid_fill)
    {
        VkPhysicalDeviceFeatures supported{};
        vkGetPhysicalDeviceFeatures(physical_device, &supported);

        if (request_non_solid_fill && !supported.fillModeNonSolid)
            throw std::runtime_error("Non-solid polygon fill is not supported");

        if (request_multi_draw_indirect && !supported.multiDrawIndirect)
            throw std::runtime_error("Multi draw indirect is not supported.");

        if (request_draw_indirect_first_instance && !supported.drawIndirectFirstInstance)
        {
            throw std::runtime_error("Draw indirect first instance is not supported.");
        }

        if (request_sampler_anisotropy && !supported.samplerAnisotropy)
            throw std::runtime_error("Sampler anisotropy is not supported.");
    }

    // Extended features
    if (!request_descriptor_indexing && !request_ray_tracing)
        return;

    if (properties.apiVersion < VK_API_VERSION_1_2)
    {
        throw std::runtime_error("Vulkan 1.2 or newer required.");
    }

    VkPhysicalDeviceVulkan12Features supported12{};
    supported12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;

    VkPhysicalDeviceRayTracingPipelineFeaturesKHR ray_tracing{};
    ray_tracing.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;

    VkPhysicalDeviceAccelerationStructureFeaturesKHR acceleration_structure{};
    acceleration_structure.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;

    if (request_ray_tracing)
    {
        supported12.pNext = &ray_tracing;
        ray_tracing.pNext = &acceleration_structure;
    }

    VkPhysicalDeviceFeatures2 supported{};
    supported.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    supported.pNext = &supported12;

    vkGetPhysicalDeviceFeatures2(physical_device, &supported);

    // Descriptor indexing
    if (request_descriptor_indexing)
    {
        if (!supported12.runtimeDescriptorArray)
            throw std::runtime_error("Runtime descriptor arrays are not supported.");

        if (!supported12.shaderSampledImageArrayNonUniformIndexing)
            throw std::runtime_error("Non-uniform sampled image array indexing is not supported.");

        if (!supported12.descriptorBindingPartiallyBound)
            throw std::runtime_error("Partially bound descriptor arrays are not supported.");

        if (!supported12.descriptorBindingVariableDescriptorCount)
            throw std::runtime_error("Variable descriptor counts are not supported.");
    }

    // Ray tracing
    if (request_ray_tracing)
    {
        if (!ray_tracing.rayTracingPipeline)
        {
            throw std::runtime_error("Ray tracing pipeline is not supported.");
        }

        if (!acceleration_structure.accelerationStructure)
        {
            throw std::runtime_error("Acceleration structures are not supported.");
        }

        if (!supported12.bufferDeviceAddress)
        {
            throw std::runtime_error("Buffer device address is not supported.");
        }

        if (!supported12.vulkanMemoryModel)
        {
            throw std::runtime_error("Vulkan memory model is not supported.");
        }
    }
}

Device::Device(const PhysicalDevice& physical_device, const DeviceDesc& desc, const Surface* surface)
    : m_impl(std::make_unique<Impl>())
{
    OGFX_LOG("Creating Vulkan logical device");

    VkPhysicalDevice vk_physical_device = vulkan::VulkanAccess::physical_device(physical_device);

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(vk_physical_device, &properties);

    m_resource_limits = get_resource_limits(properties.limits);

    ogfx::QueueFamilyIndices indices = physical_device.find_queue_families(surface);
    std::set<uint32_t> unique_queue_families;

    const bool request_graphics = ogfx::has_flag(desc.queues, ogfx::DeviceQueue::Graphics);
    const bool request_compute = ogfx::has_flag(desc.queues, ogfx::DeviceQueue::Compute);
    const bool request_transfer = ogfx::has_flag(desc.queues, ogfx::DeviceQueue::Transfer);
    const bool request_present = ogfx::has_flag(desc.queues, ogfx::DeviceQueue::Present);

    if (request_graphics)
    {
        if (!indices.graphics_family.has_value())
            throw std::runtime_error("Graphics queue requested but not available");

        unique_queue_families.insert(indices.graphics_family.value());
    }

    if (request_compute)
    {
        if (!indices.compute_family.has_value())
            throw std::runtime_error("Compute queue requested but not available");

        unique_queue_families.insert(indices.compute_family.value());
    }

    if (request_transfer)
    {
        if (!indices.transfer_family.has_value())
            throw std::runtime_error("Transfer queue requested but not available");

        unique_queue_families.insert(indices.transfer_family.value());
    }

    if (request_present)
    {
        if (!indices.present_family.has_value())
            throw std::runtime_error("Present queue requested but not available");

        unique_queue_families.insert(indices.present_family.value());
    }

    // Queues
    std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
    float queue_priority = 1.0f;
    for (uint32_t queue_family : unique_queue_families)
    {
        VkDeviceQueueCreateInfo queue_create_info{};
        queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;

        queue_create_info.queueFamilyIndex = queue_family;
        queue_create_info.queueCount = 1;
        queue_create_info.pQueuePriorities = &queue_priority;

        queue_create_infos.push_back(queue_create_info);
    }

    // Requested features
    const bool request_multi_draw_indirect = ogfx::has_flag(desc.features, ogfx::DeviceFeature::MultiDrawIndirect);
    const bool request_draw_indirect_first_instance =
        ogfx::has_flag(desc.features, ogfx::DeviceFeature::DrawIndirectFirstInstance);
    const bool request_sampler_anisotropy = ogfx::has_flag(desc.features, ogfx::DeviceFeature::SamplerAnisotropy);
    const bool request_ray_tracing = ogfx::has_flag(desc.features, ogfx::DeviceFeature::RayTracing);
    const bool request_descriptor_indexing = ogfx::has_flag(desc.features, ogfx::DeviceFeature::DescriptorIndexing);

    OGFX_LOG("Requested device features:");

    if (request_multi_draw_indirect)
        OGFX_LOG("  Multi draw indirect");

    if (request_draw_indirect_first_instance)
        OGFX_LOG("  Draw indirect first instance");

    if (request_sampler_anisotropy)
        OGFX_LOG("  Sampler anisotropy");

    if (request_ray_tracing)
        OGFX_LOG("  Ray tracing");

    if (request_descriptor_indexing)
        OGFX_LOG("  Descriptor indexing");

    // Verify supported features
    check_device_features_support(vk_physical_device, properties, desc.features);
    m_enabled_features = desc.features;

    // Vulkan 1.0 features
    VkPhysicalDeviceFeatures device_features{};
    device_features.multiDrawIndirect = request_multi_draw_indirect ? VK_TRUE : VK_FALSE;
    device_features.drawIndirectFirstInstance = request_draw_indirect_first_instance ? VK_TRUE : VK_FALSE;
    device_features.samplerAnisotropy = request_sampler_anisotropy ? VK_TRUE : VK_FALSE;
    device_features.fillModeNonSolid = ogfx::has_flag(desc.features, ogfx::DeviceFeature::NonSolidFill);

    // Vulkan 1.2 features
    VkPhysicalDeviceVulkan12Features enabled12{};
    enabled12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;

    if (request_descriptor_indexing)
    {
        enabled12.runtimeDescriptorArray = VK_TRUE;
        enabled12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
        enabled12.descriptorBindingPartiallyBound = VK_TRUE;
        enabled12.descriptorBindingVariableDescriptorCount = VK_TRUE;
    }

    if (request_ray_tracing)
    {
        enabled12.bufferDeviceAddress = VK_TRUE;
        enabled12.vulkanMemoryModel = VK_TRUE;
    }

    // Ray tracing extension features
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR ray_tracing_features{};
    ray_tracing_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;

    VkPhysicalDeviceAccelerationStructureFeaturesKHR acceleration_structure_features{};
    acceleration_structure_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;

    if (request_ray_tracing)
    {
        ray_tracing_features.rayTracingPipeline = VK_TRUE;
        acceleration_structure_features.accelerationStructure = VK_TRUE;

        enabled12.pNext = &ray_tracing_features;
        ray_tracing_features.pNext = &acceleration_structure_features;
    }

    const bool request_smooth_lines = has_flag(desc.features, DeviceFeature::SmoothLines);
    const char* line_extension = request_smooth_lines ? smooth_line_extension(vk_physical_device) : nullptr;
    if (request_smooth_lines && !line_extension)
        throw std::runtime_error("Smooth line rasterization is not supported");

    VkPhysicalDeviceLineRasterizationFeaturesEXT line_features{};
    line_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT;
    line_features.smoothLines = request_smooth_lines ? VK_TRUE : VK_FALSE;

    // Main feature chain
    VkPhysicalDeviceFeatures2 enabled_features{};
    enabled_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;

    enabled_features.features = device_features;

    if (request_descriptor_indexing || request_ray_tracing)
    {
        enabled_features.pNext = &enabled12;
    }

    if (request_smooth_lines)
    {
        line_features.pNext = enabled_features.pNext;
        enabled_features.pNext = &line_features;
    }

    // Extensions
    std::vector<const char*> extensions;
    if (line_extension)
        extensions.push_back(line_extension);

    if (request_present)
    {
        extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    }

    if (request_ray_tracing)
    {
        extensions.push_back(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME);
        extensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
        extensions.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
        extensions.push_back(VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME);
    }

    // Logical device
    VkDeviceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

    create_info.pQueueCreateInfos = queue_create_infos.data();
    create_info.queueCreateInfoCount = static_cast<uint32_t>(queue_create_infos.size());

    create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());

    create_info.ppEnabledExtensionNames = extensions.data();
    create_info.enabledLayerCount = 0;

    create_info.pEnabledFeatures = nullptr;
    create_info.pNext = &enabled_features;

    if (vkCreateDevice(vk_physical_device, &create_info, nullptr, &m_impl->m_device) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to create logical device");
        throw std::runtime_error("Failed to create logical device!");
    }

    OGFX_LOG("Vulkan logical device created");

    // Extension function pointers
    if (request_ray_tracing)
    {
        vkGetBufferDeviceAddressKHR = reinterpret_cast<PFN_vkGetBufferDeviceAddressKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkGetBufferDeviceAddressKHR"));

        vkGetAccelerationStructureDeviceAddressKHR = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkGetAccelerationStructureDeviceAddressKHR"));

        vkCreateAccelerationStructureKHR = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkCreateAccelerationStructureKHR"));

        vkDestroyAccelerationStructureKHR = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkDestroyAccelerationStructureKHR"));

        vkGetAccelerationStructureBuildSizesKHR = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkGetAccelerationStructureBuildSizesKHR"));

        vkCmdBuildAccelerationStructuresKHR = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkCmdBuildAccelerationStructuresKHR"));

        vkCreateRayTracingPipelinesKHR = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkCreateRayTracingPipelinesKHR"));

        vkCmdTraceRaysKHR =
            reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(m_impl->m_device, "vkCmdTraceRaysKHR"));

        vkGetRayTracingShaderGroupHandlesKHR = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(
            vkGetDeviceProcAddr(m_impl->m_device, "vkGetRayTracingShaderGroupHandlesKHR"));
    }

    // Get queues
    if (request_transfer && indices.transfer_family.has_value())
    {
        Queue& queue = this->queue(QueueType::Transfer);

        vulkan::VulkanAccess::set_queue_family_index(queue, indices.transfer_family.value());
        VkQueue& vk_queue = vulkan::VulkanAccess::queue(queue);
        vkGetDeviceQueue(m_impl->m_device, vulkan::VulkanAccess::queue_family_index(queue), 0, &vk_queue);

        OGFX_LOG("Retrieved transfer queue (family " + std::to_string(indices.transfer_family.value()) + ")");
    }

    if (request_graphics && indices.graphics_family.has_value())
    {
        Queue& queue = this->queue(QueueType::Graphics);

        vulkan::VulkanAccess::set_queue_family_index(queue, indices.graphics_family.value());
        VkQueue& vk_queue = vulkan::VulkanAccess::queue(queue);
        vkGetDeviceQueue(m_impl->m_device, vulkan::VulkanAccess::queue_family_index(queue), 0, &vk_queue);

        OGFX_LOG("Retrieved graphics queue (family " + std::to_string(indices.graphics_family.value()) + ")");
    }

    if (request_compute && indices.compute_family.has_value())
    {
        Queue& queue = this->queue(QueueType::Compute);

        vulkan::VulkanAccess::set_queue_family_index(queue, indices.compute_family.value());
        VkQueue& vk_queue = vulkan::VulkanAccess::queue(queue);
        vkGetDeviceQueue(m_impl->m_device, vulkan::VulkanAccess::queue_family_index(queue), 0, &vk_queue);

        OGFX_LOG("Retrieved compute queue (family " + std::to_string(indices.compute_family.value()) + ")");
    }

    if (request_present && indices.present_family.has_value())
    {
        Queue& queue = this->queue(QueueType::Present);

        vulkan::VulkanAccess::set_queue_family_index(queue, indices.present_family.value());
        VkQueue& vk_queue = vulkan::VulkanAccess::queue(queue);
        vkGetDeviceQueue(m_impl->m_device, vulkan::VulkanAccess::queue_family_index(queue), 0, &vk_queue);

        OGFX_LOG("Retrieved present queue (family " + std::to_string(indices.present_family.value()) + ")");
    }
}

Device::~Device()
{
    if (m_impl && m_impl->m_device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(m_impl->m_device, nullptr);

        OGFX_LOG("Vulkan logical device destroyed");
    }
}

Device::Device(Device&&) noexcept = default;
Device& Device::operator=(Device&&) noexcept = default;

void Device::wait_idle()
{
    OGFX_LOG("Waiting for Vulkan device to become idle");

    if (vkDeviceWaitIdle(m_impl->m_device) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to wait for Vulkan device idle");
        throw std::runtime_error("Failed to wait for Vulkan device idle.");
    }

    OGFX_LOG("Vulkan device is idle");
}

} // namespace ogfx
