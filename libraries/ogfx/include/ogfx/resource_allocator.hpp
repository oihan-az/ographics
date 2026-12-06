#ifndef OGFX_RESOURCE_ALLOCATOR_HPP
#define OGFX_RESOURCE_ALLOCATOR_HPP

#include <ogfx/resource_type.hpp>

#include <cstdint>
#include <memory>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Device;
class ResourceSet;

struct DescriptorPoolSize
{
    ResourceType type = ResourceType::Undefined;
    uint32_t descriptor_count = 0;
};

struct DescriptorPoolDesc
{
    uint32_t max_sets = 1;
    std::vector<DescriptorPoolSize> sizes;
};

class ResourceAllocator
{
  public:
    ResourceAllocator(const Device& device, uint32_t max_sets_per_pool = 64);
    ~ResourceAllocator();

    ResourceAllocator(const ResourceAllocator&) = delete;
    ResourceAllocator& operator=(const ResourceAllocator&) = delete;

    ResourceAllocator(ResourceAllocator&&) noexcept;
    ResourceAllocator& operator=(ResourceAllocator&&) noexcept;

    void create_pool(const DescriptorPoolDesc& desc);
    void allocate(ResourceSet& resource_set);
    void free(ResourceSet& resource_set);

  private:
    friend class vulkan::VulkanAccess;

    uint32_t m_max_sets_per_pool = 0;

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_RESOURCE_ALLOCATOR_HPP
