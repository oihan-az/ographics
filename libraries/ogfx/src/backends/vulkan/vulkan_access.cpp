#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_command_buffer.hpp"
#include "vk_command_pool.hpp"
#include "vk_device.hpp"
#include "vk_instance.hpp"
#include "vk_physical_device.hpp"
#include "vk_queue.hpp"
#include "vk_render_pass.hpp"
#include "vk_framebuffer.hpp"
#include "vk_swapchain.hpp"
#include "vk_surface.hpp"
#include "vk_semaphore.hpp"
#include "vk_fence.hpp"
#include "vk_shader.hpp"
#include "vk_pipeline_layout.hpp"
#include "vk_pipeline.hpp"
#include "vk_resource_set.hpp"
#include "vk_resource_set_layout.hpp"
#include "vk_buffer.hpp"
#include "vk_image_view.hpp"
#include "vk_image.hpp"
#include "vk_sampler.hpp"
#include "vk_acc_struct.hpp"
#include "vk_ray_tracing_pipeline.hpp"
#include "vk_query_pool.hpp"

namespace ogfx::vulkan
{

VkInstance& VulkanAccess::instance(const Instance& instance)
{
    return instance.m_impl->m_instance;
}

VkPhysicalDevice& VulkanAccess::physical_device(const PhysicalDevice& physical_device)
{
    return physical_device.m_impl->m_physical_device;
}

std::unique_ptr<PhysicalDevice::Impl> VulkanAccess::create_physical_device()
{
    return std::make_unique<PhysicalDevice::Impl>();
}

VkDevice& VulkanAccess::device(const Device& device)
{
    return device.m_impl->m_device;
}

VkSwapchainKHR& VulkanAccess::swapchain(const Swapchain& swapchain)
{
    return swapchain.m_impl->m_swapchain;
}

VkSurfaceKHR& VulkanAccess::surface(const Surface& surface)
{
    return surface.m_impl->m_surface;
}

VkSemaphore& VulkanAccess::semaphore(const Semaphore& semaphore)
{
    return semaphore.m_impl->m_semaphore;
}

VkFence& VulkanAccess::fence(const Fence& fence)
{
    return fence.m_impl->m_fence;
}

uint32_t VulkanAccess::queue_family_index(const Queue& queue)
{
    return queue.m_impl->m_family_index;
}

void VulkanAccess::set_queue_family_index(Queue& queue, uint32_t family_index)
{
    queue.m_impl->m_family_index = family_index;
}

VkQueue& VulkanAccess::queue(const Queue& queue)
{
    return queue.m_impl->m_queue;
}

VkCommandBuffer& VulkanAccess::command_buffer(const CommandBuffer& command_buffer)
{
    return command_buffer.m_impl->m_command_buffer;
}

VkCommandPool& VulkanAccess::command_pool(const CommandPool& command_pool)
{
    return command_pool.m_impl->m_command_pool;
}

VkDevice& VulkanAccess::command_pool_device(const CommandPool& command_pool)
{
    return command_pool.m_impl->m_device;
}

VkRenderPass& VulkanAccess::render_pass(const RenderPass& render_pass)
{
    return render_pass.m_impl->m_render_pass;
}

VkFramebuffer& VulkanAccess::framebuffer(const Framebuffer& framebuffer)
{
    return framebuffer.m_impl->m_framebuffer;
}

VkShaderModule& VulkanAccess::shader_module(const Shader& shader)
{
    return shader.m_impl->m_shader_module;
}

VkPipelineLayout& VulkanAccess::pipeline_layout(const PipelineLayout& pipeline_layout)
{
    return pipeline_layout.m_impl->m_pipeline_layout;
}

VkPipeline& VulkanAccess::pipeline(const Pipeline& pipeline)
{
    return pipeline.m_impl->m_pipeline;
}

VkDescriptorSetLayout& VulkanAccess::descriptor_set_layout(const ResourceSetLayout& resource_set_layout)
{
    return resource_set_layout.m_impl->m_descriptor_set_layout;
}

VkDescriptorSet& VulkanAccess::descriptor_set(const ResourceSet& resource_set) 
{
    return resource_set.m_impl->m_descriptor_set;
}

void VulkanAccess::set_descriptor_set(ResourceSet& resource_set, VkDescriptorSet descriptor_set)
{
    resource_set.m_impl->m_descriptor_set = descriptor_set;
}

VkBuffer& VulkanAccess::buffer(const Buffer& buffer)
{
    return buffer.m_impl->m_buffer;
}

VkImage& VulkanAccess::image(const Image& image)
{
    return image.m_impl->m_image;
}

void VulkanAccess::set_image(const Image& image, VkImage vk_image)
{
    image.m_impl->m_image = vk_image;
}

VkDevice& VulkanAccess::image_device(const Image& image)
{
    return image.m_impl->m_device;
}

VkPhysicalDevice& VulkanAccess::image_physical_device(const Image& image)
{
    return image.m_impl->m_physical_device;
}

VkImageView& VulkanAccess::image_view(const ImageView& image_view)
{
    return image_view.m_impl->m_image_view;
}

VkSampler& VulkanAccess::sampler(const Sampler& sampler)
{
    return sampler.m_impl->m_sampler;
}

VkAccelerationStructureKHR& VulkanAccess::acceleration_structure(const AccelerationStructure& acc_struct)
{
    return acc_struct.m_impl->m_acceleration_structure;
}

std::unique_ptr<Buffer>& VulkanAccess::scratch_buffer(const AccelerationStructure& acc_struct)
{
    return acc_struct.m_impl->m_scratch_buffer;
}

VkBuildAccelerationStructureFlagsKHR& VulkanAccess::build_flags(const AccelerationStructure& acc_struct)
{
    return acc_struct.m_impl->m_build_flags;
}

const std::vector<uint32_t>& VulkanAccess::primitive_counts(const AccelerationStructure& acc_struct)
{
    return acc_struct.m_impl->m_primitive_counts;
}

const std::vector<VkAccelerationStructureGeometryKHR>& VulkanAccess::geometries(const AccelerationStructure& acc_struct)
{
    return acc_struct.m_impl->m_geometries;
}

uint32_t VulkanAccess::handle_size(const RayTracingPipeline& ray_tracing_pipeline)
{
    return ray_tracing_pipeline.m_impl->m_handle_size;
}

uint32_t VulkanAccess::miss_count(const RayTracingPipeline& ray_tracing_pipeline)
{
    return ray_tracing_pipeline.m_impl->m_miss_count;
}

uint32_t VulkanAccess::hit_count(const RayTracingPipeline& ray_tracing_pipeline)
{
    return ray_tracing_pipeline.m_impl->m_hit_count;
}

VkQueryPool VulkanAccess::query_pool(const QueryPool& query_pool)
{
    return query_pool.m_impl ? query_pool.m_impl->m_query_pool : VK_NULL_HANDLE;
}

} // namespace ogfx::vulkan