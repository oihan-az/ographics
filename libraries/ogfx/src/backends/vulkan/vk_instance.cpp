#include <debug.hpp>
#include <ogfx/enum_string.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_instance.hpp"
#include "vk_instance_extensions.hpp"
#include "vk_physical_device.hpp"

#include <cstring>
#include <stdexcept>
#include <vector>
#include <iostream>

namespace
{

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
                                              VkDebugUtilsMessageTypeFlagsEXT message_type,
                                              const VkDebugUtilsMessengerCallbackDataEXT* callback_data,
                                              void* user_data)
{
    if (message_severity < VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        return VK_FALSE;

    const char* type_string = "[General]";
    if (message_type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
    {
        type_string = "[Validation]";
    }
    else if (message_type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
    {
        type_string = "[Performance]";
    }

    if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        std::cerr << "[VK ERROR] " << type_string << " " << callback_data->pMessage << '\n';
    }
    else if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
    {
        std::cerr << "[VK WARNING] " << type_string << " " << callback_data->pMessage << '\n';
    }
    else if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
    {
        std::cout << "[VK INFO] " << type_string << " " << callback_data->pMessage << '\n';
    }
    else
    {
        std::cout << "[VK VERBOSE] " << type_string << " " << callback_data->pMessage << '\n';
    }

    return VK_FALSE;
}

VkResult create_debug_utils_messenger_ext(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* create_info,
                                          const VkAllocationCallbacks* allocator,
                                          VkDebugUtilsMessengerEXT* debug_messenger)
{
    auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    if (func != nullptr)
    {
        return func(instance, create_info, allocator, debug_messenger);
    }
    return VK_ERROR_EXTENSION_NOT_PRESENT;
}

void destroy_debug_utils_messenger_ext(VkInstance instance, VkDebugUtilsMessengerEXT debug_messenger,
                                       const VkAllocationCallbacks* allocator)
{
    auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    if (func != nullptr)
    {
        func(instance, debug_messenger, allocator);
    }
}

void populate_debug_messenger_create_info(VkDebugUtilsMessengerCreateInfoEXT& create_info)
{
    create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    create_info.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    create_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    create_info.pfnUserCallback = debug_callback;
}

} // namespace

namespace ogfx
{

Instance::Instance(const InstanceDesc& desc) : m_impl(std::make_unique<Impl>())
{
    OGFX_LOG(std::string("Creating Vulkan instance for app \"") + desc.application_name + "\"");

    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = desc.application_name;
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = desc.engine_name;
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &app_info;

    // Extensions
    std::vector<const char*> extensions = to_vk_instance_extensions(desc.extensions);
    OGFX_LOG(std::string("Enabling Vulkan instance extensions: ") + to_string_bitmask(desc.extensions));
    const bool debug_enabled = has_flag(desc.extensions, InstanceExtension::DebugUtils);
    create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    create_info.ppEnabledExtensionNames = extensions.data();

    // Validation layers
    const std::vector<const char*> validation_layers = {"VK_LAYER_KHRONOS_validation"};
    VkDebugUtilsMessengerCreateInfoEXT debug_create_info{};
    if (debug_enabled)
    {
        {
            // Get available validation layers
            uint32_t layer_count;
            vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
            std::vector<VkLayerProperties> available_layers(layer_count);
            vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

            // Check validation layer support
            for (const char* layer_name : validation_layers)
            {
                bool layer_found = false;

                for (const auto& layer_properties : available_layers)
                {
                    if (strcmp(layer_name, layer_properties.layerName) == 0)
                    {
                        layer_found = true;
                        break;
                    }
                }

                if (!layer_found)
                {
                    throw std::runtime_error("Validation layers requested, but not available!");
                }
            }
        }

        create_info.enabledLayerCount = static_cast<uint32_t>(validation_layers.size());
        create_info.ppEnabledLayerNames = validation_layers.data();

        populate_debug_messenger_create_info(debug_create_info);
        create_info.pNext = &debug_create_info;
    }
    else
    {
        create_info.enabledLayerCount = 0;
        create_info.pNext = nullptr;
    }

    if (vkCreateInstance(&create_info, nullptr, &m_impl->m_instance) != VK_SUCCESS)
    {
        OGFX_LOG_ERROR("Failed to create Vulkan instance");
        throw std::runtime_error("Failed to create instance!");
    }

    // Create the persistent debug messenger
    if (debug_enabled)
    {
        if (create_debug_utils_messenger_ext(m_impl->m_instance, &debug_create_info, nullptr,
                                             &m_impl->m_debug_messenger) != VK_SUCCESS)
        {
            OGFX_LOG_ERROR("Failed to set up debug messenger");
            throw std::runtime_error("Failed to set up debug messenger!");
        }
    }

    OGFX_LOG("Vulkan instance created");
}

Instance::~Instance()
{
    if (m_impl->m_instance != VK_NULL_HANDLE)
    {
        if (m_impl->m_debug_messenger != VK_NULL_HANDLE)
        {
            destroy_debug_utils_messenger_ext(m_impl->m_instance, m_impl->m_debug_messenger, nullptr);
        }

        vkDestroyInstance(m_impl->m_instance, nullptr);

        OGFX_LOG("Vulkan instance destroyed");
    }
}

Instance::Instance(Instance&&) noexcept = default;

Instance& Instance::operator=(Instance&&) noexcept = default;

[[nodiscard]] NativeInstanceHandle Instance::native_handle() const
{
    return reinterpret_cast<void*>(m_impl->m_instance);
}

std::vector<PhysicalDevice> Instance::enumerate_physical_devices() const
{
    uint32_t device_count = 0;
    vkEnumeratePhysicalDevices(m_impl->m_instance, &device_count, nullptr);

    std::vector<VkPhysicalDevice> vk_devices(device_count);
    vkEnumeratePhysicalDevices(m_impl->m_instance, &device_count, vk_devices.data());

    OGFX_LOG("Found " + std::to_string(device_count) + " physical device(s)");

    std::vector<PhysicalDevice> devices;
    devices.reserve(device_count);
    for (VkPhysicalDevice& vk_device : vk_devices)
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(vk_device, &properties);

        // Store the properties
        PhysicalDeviceDesc desc;
        desc.name = properties.deviceName;
        desc.vendor_id = properties.vendorID;
        desc.device_id = properties.deviceID;
        desc.api_version = properties.apiVersion;
        desc.driver_version = properties.driverVersion;

        // Create a physical device abstraction
        auto impl = vulkan::VulkanAccess::create_physical_device();
        impl->m_physical_device = vk_device;
        devices.emplace_back(desc, std::move(impl));

        OGFX_LOG("Physical device [" + std::to_string(devices.size() - 1) + "]: " + devices.back().m_desc.name);
    }

    return devices;
}

PhysicalDevice Instance::pick_physical_device(const std::vector<PhysicalDevice>& physical_devices) const
{
    if (physical_devices.empty())
    {
        OGFX_LOG_ERROR("Cannot select a physical device: none available");
        throw std::runtime_error("No physical devices available.");
    }

    // TODO: Pick based on requirements
    const PhysicalDevice& selected_device = physical_devices.front();

    OGFX_LOG("Selected physical device: " + selected_device.m_desc.name);

    auto impl = vulkan::VulkanAccess::create_physical_device();
    impl->m_physical_device = vulkan::VulkanAccess::physical_device(selected_device);

    return PhysicalDevice(selected_device.desc(), std::move(impl));
}

} // namespace ogfx
