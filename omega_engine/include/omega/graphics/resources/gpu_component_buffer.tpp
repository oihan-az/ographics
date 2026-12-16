#ifndef OMEGA_GPU_COMPONENT_BUFFER_TPP
#define OMEGA_GPU_COMPONENT_BUFFER_TPP

#include <omega/core/component/component_system.hpp>

#include <orendergraph/render_graph.hpp>

#include <algorithm>
#include <cstring>
#include <cassert>
#include <unordered_set>

namespace omega
{

template <typename T, typename TGpu>
ComponentGpuBuffer<T, TGpu>::ComponentGpuBuffer(ComponentSystem& components) : m_components(components)
{
}

template <typename T, typename TGpu> bool ComponentGpuBuffer<T, TGpu>::create(orendergraph::RenderGraph& rg)
{
    const auto& storage = m_components.get_storage<T>();
    const uint64_t required_size = std::max<uint64_t>(storage.size() * sizeof(TGpu), sizeof(TGpu));

    ogfx::BufferDesc desc{};
    desc.size = required_size;
    desc.usage = ogfx::BufferUsage::Storage | ogfx::BufferUsage::TransferSrc | ogfx::BufferUsage::TransferDst;
    desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;
    if (!m_buffer.create(rg, desc))
        return false;

    return true;
}

template <typename T, typename TGpu>
template <typename TMapper>
bool ComponentGpuBuffer<T, TGpu>::process_frame(orendergraph::RenderGraph& rg,
                                                const std::vector<ComponentEvent<T>>& events, TMapper&& mapper,
                                                bool force_upload_all)
{
    auto& storage = m_components.get_storage<T>();

    const uint64_t required_size = std::max<uint64_t>(storage.size() * sizeof(TGpu), sizeof(TGpu));
    const uint64_t previous_capacity = m_buffer.get_capacity();

    if (!m_buffer.ensure_capacity(rg, required_size))
        throw std::runtime_error("Failed to grow GPU component buffer");

    const bool buffer_changed = m_buffer.get_capacity() != previous_capacity;
    if (force_upload_all || buffer_changed)
        upload_all(rg, mapper);
    else
        process_events(rg, events, mapper);

    return buffer_changed;
}

template <typename T, typename TGpu>
template <typename TMapper>
void ComponentGpuBuffer<T, TGpu>::upload_all(orendergraph::RenderGraph& rg, TMapper&& mapper)
{
    const auto& storage = m_components.get_storage<T>();
    m_size = static_cast<uint32_t>(storage.size());
    if (m_size == 0)
        return;

    std::vector<TGpu> data;
    data.reserve(m_size);
    for (uint32_t i = 0; i < m_size; ++i)
    {
        const Entity entity = storage.entity_at(i);
        const T* component = storage.get(entity);
        if (!component)
            throw std::logic_error("Invalid dense component storage");

        data.push_back(mapper(*component, entity));
    }

    ogfx::Buffer* buffer = rg.get_resource(m_buffer.get_handle());

    ogfx::BufferWriteInfo write_info{};
    write_info.data = data.data();
    write_info.size = data.size() * sizeof(TGpu);
    buffer->write(write_info);
}

template <typename T, typename TGpu>
template <typename TMapper>
void ComponentGpuBuffer<T, TGpu>::write_component(Entity entity, orendergraph::RenderGraph& rg, TMapper&& mapper)
{
    const auto& storage = m_components.get_storage<T>();
    const T* component = storage.get(entity);
    if (!component)
        return;

    const uint32_t index = storage.get_index(entity);
    const TGpu data = mapper(*component, entity);

    ogfx::Buffer* buffer = rg.get_resource(m_buffer.get_handle());

    ogfx::BufferWriteInfo write_info{};
    write_info.data = &data;
    write_info.size = sizeof(TGpu);
    write_info.offset = index * sizeof(TGpu);
    buffer->write(write_info);
}

template <typename T, typename TGpu>
template <typename TMapper>
void ComponentGpuBuffer<T, TGpu>::process_events(orendergraph::RenderGraph& rg,
                                                 const std::vector<ComponentEvent<T>>& events, TMapper&& mapper)
{
    const auto& storage = m_components.get_storage<T>();

    std::unordered_set<uint32_t> dirty_indices;

    for (const auto& event : events)
    {
        switch (event.type)
        {
        case ComponentEventType::Added:
            ++m_size;
            [[fallthrough]];
        case ComponentEventType::Modified:
        {
            if (storage.get(event.entity))
                dirty_indices.insert(storage.get_index(event.entity));

            break;
        }

        case ComponentEventType::Removed:
        {
            assert(m_size > 0);
            --m_size;

            if (event.swap_info.new_index < storage.size())
                dirty_indices.insert(event.swap_info.new_index);

            break;
        }
        }
    }

    assert(m_size == storage.size());

    for (uint32_t index : dirty_indices)
        write_component(storage.entity_at(index), rg, mapper);
}

template <typename T, typename TGpu> uint32_t ComponentGpuBuffer<T, TGpu>::size() const
{
    return m_size;
}

template <typename T, typename TGpu> DynamicBuffer& ComponentGpuBuffer<T, TGpu>::get_buffer()
{
    return m_buffer;
}

template <typename T, typename TGpu> const DynamicBuffer& ComponentGpuBuffer<T, TGpu>::get_buffer() const
{
    return m_buffer;
}

} // namespace omega

#endif // OMEGA_GPU_COMPONENT_BUFFER_TPP
