#ifndef OGFX_VULKAN_ACCESS_HPP
#define OGFX_VULKAN_ACCESS_HPP

#include <ogfx/command_buffer.hpp>
#include <ogfx/command_pool.hpp>
#include <ogfx/device.hpp>
#include <ogfx/instance.hpp>
#include <ogfx/physical_device.hpp>
#include <ogfx/queue.hpp>
#include <ogfx/queue_families.hpp>
#include <ogfx/render_pass.hpp>
#include <ogfx/framebuffer.hpp>
#include <ogfx/swapchain.hpp>
#include <ogfx/surface.hpp>
#include <ogfx/semaphore.hpp>
#include <ogfx/fence.hpp>
#include <ogfx/shader.hpp>
#include <ogfx/pipeline_layout.hpp>
#include <ogfx/pipeline.hpp>
#include <ogfx/resource_set.hpp>
#include <ogfx/buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>
#include <ogfx/sampler.hpp>
#include <ogfx/acc_struct.hpp>
#include <ogfx/query_pool.hpp>

#include <vulkan/vulkan.h>

namespace ogfx::vulkan
{

class VulkanAccess
{
  public:
    static VkInstance& instance(const Instance& instance);
    static VkPhysicalDevice& physical_device(const PhysicalDevice& physical_device);
    static std::unique_ptr<PhysicalDevice::Impl> create_physical_device();
    static VkDevice& device(const Device& device);
    static VkSwapchainKHR& swapchain(const Swapchain& swapchain);
    static VkSurfaceKHR& surface(const Surface& surface);
    static VkSemaphore& semaphore(const Semaphore& semaphore);
    static VkFence& fence(const Fence& fence);
    static uint32_t queue_family_index(const Queue& queue);
    static void set_queue_family_index(Queue& queue, uint32_t family_index);
    static VkQueue& queue(const Queue& queue);
    static VkCommandBuffer& command_buffer(const CommandBuffer& command_buffer);
    static VkCommandPool& command_pool(const CommandPool& command_pool);
    static VkDevice& command_pool_device(const CommandPool& command_pool);
    static VkRenderPass& render_pass(const RenderPass& render_pass);
    static VkFramebuffer& framebuffer(const Framebuffer& framebuffer);
    static VkShaderModule& shader_module(const Shader& shader);
    static VkPipelineLayout& pipeline_layout(const PipelineLayout& pipeline_layout);
    static VkPipeline& pipeline(const Pipeline& pipeline);
    static VkDescriptorSetLayout& descriptor_set_layout(const ResourceSetLayout& resource_set_layout);
    static VkDescriptorSet& descriptor_set(const ResourceSet& resource_set);
    static void set_descriptor_set(ResourceSet& resource_set, VkDescriptorSet descriptor_set);
    static VkBuffer& buffer(const Buffer& buffer);
    static VkImage& image(const Image& image);
    static void set_image(const Image& image, VkImage vk_image);
    static VkDevice& image_device(const Image& image);
    static VkPhysicalDevice& image_physical_device(const Image& image);
    static VkImageView& image_view(const ImageView& image_view);
    static VkSampler& sampler(const Sampler& sampler);
    static VkAccelerationStructureKHR& acceleration_structure(const AccelerationStructure& acc_struct);
    static std::unique_ptr<Buffer>& scratch_buffer(const AccelerationStructure& acc_struct);
    static VkBuildAccelerationStructureFlagsKHR& build_flags(const AccelerationStructure& acc_struct);
    static const std::vector<uint32_t>& primitive_counts(const AccelerationStructure& acc_struct);
    static const std::vector<VkAccelerationStructureGeometryKHR>& geometries(const AccelerationStructure& acc_struct);
    static uint32_t handle_size(const RayTracingPipeline& ray_tracing_pipeline);
    static uint32_t miss_count(const RayTracingPipeline& ray_tracing_pipeline);
    static uint32_t hit_count(const RayTracingPipeline& ray_tracing_pipeline);
    static VkQueryPool query_pool(const QueryPool& query_pool);
};

} // namespace ogfx::vulkan

#endif // OGFX_VULKAN_ACCESS_HPP
