#ifndef OGFX_RESOURCE_SET_HPP
#define OGFX_RESOURCE_SET_HPP

#include <ogfx/image_state.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Device;
class ResourceSetLayout;
class ResourceAllocator;
class Buffer;
class ImageView;
class Sampler;
class AccelerationStructure;

struct BufferBinding
{
    uint32_t binding = 0;
    uint32_t array_element = 0;
    const Buffer* buffer = nullptr;
    uint64_t offset = 0;
    uint64_t size = 0;
};

struct ImageBinding
{
    uint32_t binding = 0;
    uint32_t array_element = 0;
    const ImageView* image_view = nullptr;
    ImageState image_state = ImageState::ShaderRead;
};

struct SamplerBinding
{
    uint32_t binding = 0;
    uint32_t array_element = 0;
    const Sampler* sampler = nullptr;
};

struct AccelerationStructureBinding
{
    uint32_t binding = 0;
    uint32_t array_element = 0;
    const AccelerationStructure* acceleration_structure = nullptr;
};

struct ResourceSetWriteInfo
{
    std::vector<BufferBinding> buffers{};
    std::vector<ImageBinding> textures{};
    std::vector<SamplerBinding> samplers{};
    std::vector<AccelerationStructureBinding> acceleration_structures{};
};

struct ResourceSetDesc
{
    const ResourceSetLayout* layout = nullptr;
    uint32_t variable_descriptor_count = 0;
};

class ResourceSet
{
  public:
    ResourceSet(const Device& device, const ResourceSetDesc& desc);
    ~ResourceSet();

    ResourceSet(const ResourceSet&) = delete;
    ResourceSet& operator=(const ResourceSet&) = delete;

    ResourceSet(ResourceSet&&) noexcept;
    ResourceSet& operator=(ResourceSet&&) noexcept;

    void allocate(ResourceAllocator& allocator);
    void free(ResourceAllocator& allocator);

    void write(const ResourceSetWriteInfo& info);

    const ResourceSetLayout& layout() const { return *m_desc.layout; }
    uint32_t variable_descriptor_count() const { return m_desc.variable_descriptor_count; }

  private:
    friend class vulkan::VulkanAccess;

    ResourceSetDesc m_desc{};

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_RESOURCE_SET_HPP
