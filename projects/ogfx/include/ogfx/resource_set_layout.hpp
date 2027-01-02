#ifndef OGFX_RESOURCE_SET_LAYOUT_HPP
#define OGFX_RESOURCE_SET_LAYOUT_HPP

#include <ogfx/resource_type.hpp>
#include <ogfx/shader_stage.hpp>

#include <memory>
#include <vector>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Device;

OGFX_BITMASK_ENUM(ResourceBindingFlags, uint32_t, None = 0, PartiallyBound = 1u << 0,
                  VariableDescriptorCount = 1u << 1);

struct ResourceBindingDesc
{
    uint32_t binding = 0;
    ResourceType type = ResourceType::Undefined;
    uint32_t array_count = 1;
    ShaderStageFlags stages = ShaderStageFlags::None;
    ResourceBindingFlags flags = ResourceBindingFlags::None;
};

struct ResourceSetLayoutDesc
{
    std::vector<ResourceBindingDesc> bindings;
};

class ResourceSetLayout
{
  public:
    static uint32_t max_variable_descriptor_count(const Device& device, const ResourceSetLayoutDesc& desc);

    ResourceSetLayout(const Device& device, const ResourceSetLayoutDesc& desc);
    ~ResourceSetLayout();

    ResourceSetLayout(const ResourceSetLayout&) = delete;
    ResourceSetLayout& operator=(const ResourceSetLayout&) = delete;

    ResourceSetLayout(ResourceSetLayout&&) noexcept;
    ResourceSetLayout& operator=(ResourceSetLayout&&) noexcept;

    const std::vector<ResourceBindingDesc>& bindings() const { return m_desc.bindings; }

  private:
    friend class vulkan::VulkanAccess;

    ResourceSetLayoutDesc m_desc{};

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_RESOURCE_SET_LAYOUT_HPP
