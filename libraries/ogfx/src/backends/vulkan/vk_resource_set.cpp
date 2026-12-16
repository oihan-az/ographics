#include <debug.hpp>
#include <ogfx/enum_string.hpp>
#include <ogfx/resource_allocator.hpp>
#include <ogfx/resource_set_layout.hpp>
#include <ogfx/backends/vulkan/vulkan_access.hpp>

#include "vk_resource_set.hpp"
#include "vk_resource_type.hpp"
#include "vk_image_state.hpp"

#include <string>
#include <utility>

namespace ogfx
{

ResourceSet::ResourceSet(const Device& device, const ResourceSetDesc& desc)
    : m_desc(desc), m_impl(std::make_unique<Impl>())
{
    m_impl->m_device = vulkan::VulkanAccess::device(device);
}

ResourceSet::~ResourceSet() = default;

ResourceSet::ResourceSet(ResourceSet&&) noexcept = default;

ResourceSet& ResourceSet::operator=(ResourceSet&&) noexcept = default;

void ResourceSet::allocate(ResourceAllocator& allocator)
{
    allocator.allocate(*this);
}

void ResourceSet::free(ResourceAllocator& allocator)
{
    allocator.free(*this);

    m_impl->m_descriptor_set = VK_NULL_HANDLE;
}

void ResourceSet::write(const ResourceSetWriteInfo& info)
{
    OGFX_LOG("Writing descriptors:");
    OGFX_LOG("  Buffer binding count: " + std::to_string(info.buffers.size()));
    OGFX_LOG("  Texture binding count: " + std::to_string(info.textures.size()));
    OGFX_LOG("  Sampler binding count: " + std::to_string(info.samplers.size()));
    OGFX_LOG("  Acceleration Structure binding count: " + std::to_string(info.acceleration_structures.size()));

    std::vector<VkDescriptorBufferInfo> buffer_infos;
    std::vector<VkDescriptorImageInfo> texture_infos;
    std::vector<VkDescriptorImageInfo> sampler_infos;
    std::vector<VkWriteDescriptorSetAccelerationStructureKHR> as_infos;
    std::vector<VkWriteDescriptorSet> writes;

    buffer_infos.reserve(info.buffers.size());
    texture_infos.reserve(info.textures.size());
    sampler_infos.reserve(info.samplers.size());
    as_infos.reserve(info.acceleration_structures.size());
    writes.reserve(info.buffers.size() + info.textures.size() + info.samplers.size());

    for (const BufferBinding& binding : info.buffers)
    {
        OGFX_LOG("  Buffer binding:");
        OGFX_LOG("    Binding: " + std::to_string(binding.binding));
        OGFX_LOG("    Offset: " + std::to_string(binding.offset));
        OGFX_LOG("    Size: " + std::to_string(binding.size));

        const VkDescriptorType descriptor_type = to_vk_descriptor_type(m_desc.layout->bindings()[binding.binding].type);

        const VkDeviceSize range = binding.size == 0 ? VK_WHOLE_SIZE : static_cast<VkDeviceSize>(binding.size);

        buffer_infos.push_back({.buffer = vulkan::VulkanAccess::buffer(*binding.buffer),
                                .offset = static_cast<VkDeviceSize>(binding.offset),
                                .range = range});

        VkWriteDescriptorSet write{.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                                   .pNext = nullptr,
                                   .dstSet = m_impl->m_descriptor_set,
                                   .dstBinding = binding.binding,
                                   .dstArrayElement = binding.array_element,
                                   .descriptorCount = 1,
                                   .descriptorType = descriptor_type,
                                   .pImageInfo = nullptr,
                                   .pBufferInfo = &buffer_infos.back(),
                                   .pTexelBufferView = nullptr};

        writes.push_back(write);
    }

    // Sampled image descriptors
    for (const ImageBinding& binding : info.textures)
    {
        OGFX_LOG("  Image binding:");
        OGFX_LOG("    Binding: " + std::to_string(binding.binding));
        OGFX_LOG("    State: " + to_string_enum(binding.image_state));

        const VkDescriptorType descriptor_type = to_vk_descriptor_type(m_desc.layout->bindings()[binding.binding].type);

        texture_infos.push_back({.sampler = VK_NULL_HANDLE,
                                 .imageView = vulkan::VulkanAccess::image_view(*binding.image_view),
                                 .imageLayout = to_vk_image_state(binding.image_state)});

        writes.push_back({.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                          .pNext = nullptr,
                          .dstSet = m_impl->m_descriptor_set,
                          .dstBinding = binding.binding,
                          .dstArrayElement = binding.array_element,
                          .descriptorCount = 1,
                          .descriptorType = descriptor_type,
                          .pImageInfo = &texture_infos.back(),
                          .pBufferInfo = nullptr,
                          .pTexelBufferView = nullptr});
    }

    // Sampler descriptors
    for (const SamplerBinding& binding : info.samplers)
    {
        OGFX_LOG("  Sampler binding:");
        OGFX_LOG("    Binding: " + std::to_string(binding.binding));

        const VkDescriptorType descriptor_type = to_vk_descriptor_type(m_desc.layout->bindings()[binding.binding].type);

        sampler_infos.push_back({.sampler = vulkan::VulkanAccess::sampler(*binding.sampler),
                                 .imageView = VK_NULL_HANDLE,
                                 .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED});

        writes.push_back({.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                          .pNext = nullptr,
                          .dstSet = m_impl->m_descriptor_set,
                          .dstBinding = binding.binding,
                          .dstArrayElement = binding.array_element,
                          .descriptorCount = 1,
                          .descriptorType = descriptor_type,
                          .pImageInfo = &sampler_infos.back(),
                          .pBufferInfo = nullptr,
                          .pTexelBufferView = nullptr});
    }

    // Acceleration Structure descriptors
    for (const AccelerationStructureBinding& binding : info.acceleration_structures)
    {
        OGFX_LOG("  Acceleration Structure binding:");
        OGFX_LOG("    Binding: " + std::to_string(binding.binding));

        const VkDescriptorType descriptor_type = to_vk_descriptor_type(m_desc.layout->bindings()[binding.binding].type);

        VkWriteDescriptorSetAccelerationStructureKHR as_write_info{};
        as_write_info.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
        as_write_info.pNext = nullptr;
        as_write_info.accelerationStructureCount = 1;
        VkAccelerationStructureKHR vk_acc_struct =
            vulkan::VulkanAccess::acceleration_structure(*binding.acceleration_structure);
        as_write_info.pAccelerationStructures = &vk_acc_struct;

        as_infos.push_back(as_write_info);
        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.pNext = &as_infos.back();
        write.dstSet = m_impl->m_descriptor_set;
        write.dstBinding = binding.binding;
        write.dstArrayElement = binding.array_element;
        write.descriptorCount = 1;
        write.descriptorType = descriptor_type;
        write.pImageInfo = nullptr;
        write.pBufferInfo = nullptr;
        write.pTexelBufferView = nullptr;

        writes.push_back(write);
    }

    OGFX_LOG("Updating resources:");
    OGFX_LOG("  Write count: " + std::to_string(writes.size()));

    vkUpdateDescriptorSets(m_impl->m_device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);

    OGFX_LOG("Resources updated");
}

} // namespace ogfx
