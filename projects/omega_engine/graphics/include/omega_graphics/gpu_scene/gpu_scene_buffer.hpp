#ifndef OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_BUFFER_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_BUFFER_HPP

#include <omega_graphics/resources/gpu_dynamic_buffer.hpp>
#include <orendergraph/render_graph_core.hpp>

#include <algorithm>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <type_traits>

namespace omega
{

template <typename T> class GpuSceneBuffer
{
    static_assert(std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T>);

  public:
    bool create(orendergraph::RenderGraph& graph, uint64_t max_storage_range)
    {
        if (max_storage_range < sizeof(T))
            return false;

        ogfx::BufferDesc desc{};
        desc.size = sizeof(T);
        desc.usage = ogfx::BufferUsage::Storage;
        desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

        if (!m_buffer.create(graph, desc))
            return false;

        m_max_range = max_storage_range;
        ++m_binding_revision;
        return true;
    }

    void upload(orendergraph::RenderGraph& graph, std::span<const T> records)
    {
        if (!m_buffer.get_handle().is_valid())
            throw std::logic_error("GPU scene buffer has not been created");

        if (records.size() > UINT32_MAX || records.size() > m_max_range / sizeof(T))
            throw std::length_error("GPU scene table exceeds its storage buffer range");

        if (records.empty())
        {
            m_size = 0;
            return;
        }

        const uint64_t bytes = uint64_t(records.size()) * sizeof(T);

        const uint64_t previous_capacity = m_buffer.get_capacity();

        if (!m_buffer.ensure_capacity(graph, bytes))
            throw std::runtime_error("Failed to grow GPU scene buffer");

        const bool resized = previous_capacity != m_buffer.get_capacity();

        if (resized)
            ++m_binding_revision;

        const auto handle = m_buffer.get_handle();

        ogfx::BufferWriteInfo write{};
        write.data = records.data();
        write.size = bytes;

        graph.get_resource(handle)->write(write);

        if (!resized)
            graph.mark_resource_modified(handle);

        m_size = static_cast<uint32_t>(records.size());
    }

    uint64_t binding_revision() const { return m_binding_revision; }

    uint32_t size() const { return m_size; }

    orendergraph::ResourceHandle<ogfx::Buffer> get_handle() const { return m_buffer.get_handle(); }

    uint64_t descriptor_range() const { return std::min(m_buffer.get_capacity(), m_max_range); }

    void release(orendergraph::RenderGraph& graph)
    {
        if (m_buffer.get_handle().is_valid())
            ++m_binding_revision;

        m_buffer.release(graph);

        m_size = 0;
        m_max_range = 0;
    }

  private:
    DynamicBuffer m_buffer;

    uint64_t m_binding_revision = 0;
    uint64_t m_max_range = 0;
    uint32_t m_size = 0;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_GPU_SCENE_BUFFER_HPP
