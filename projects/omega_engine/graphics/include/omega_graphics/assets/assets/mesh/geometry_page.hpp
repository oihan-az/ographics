#ifndef OMEGA_GRAPHICS_ASSET_GEOMETRY_PAGE_HPP
#define OMEGA_GRAPHICS_ASSET_GEOMETRY_PAGE_HPP

#include <omega/core/memory/range_allocator.hpp>

#include <omega_graphics/assets/assets/mesh/vertex_page_layout.hpp>
#include <omega_graphics/assets/residency/budget_deferred.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/commands/binding_commands.hpp>

#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>
#include <span>

namespace omega::asset_detail
{

struct GeometryPage
{
    GeometryPage(const ogfx::PhysicalDevice& physical, const ogfx::Device& device, ogfx::BufferUsage usage,
                 uint32_t capacity, uint64_t bytes, uint64_t budget)
        : ranges(capacity)
    {
        if (!capacity || !bytes)
            throw std::invalid_argument("Empty geometry page");

        if (bytes > budget)
            throw BudgetDeferred("Geometry page exceeds budget");

        ogfx::BufferDesc desc{};
        desc.size = bytes;
        desc.usage = usage | ogfx::BufferUsage::Storage | ogfx::BufferUsage::TransferDst;
        desc.memory_properties = ogfx::MemoryProperty::DeviceLocal;

        buffer = std::make_unique<ogfx::Buffer>(physical, device, desc);
        buffer->allocate_memory();

        if (buffer->allocation_size() > budget)
            throw BudgetDeferred("Geometry allocation exceeds budget");

        buffer->bind_memory();
    }

    bool allocate(uint32_t count, uint32_t& offset)
    {
        if (!count || count > ranges.available())
            return false;

        // Reserve enough bookkeeping storage for future range releases
        ranges.reserve_free_ranges(uint64_t(live_ranges) + 3);

        if (!ranges.allocate(count, offset))
            return false;

        ++live_ranges;

        return true;
    }

    bool release(uint32_t offset, uint32_t count)
    {
        if (!live_ranges || !ranges.release(offset, count))
            return false;

        --live_ranges;

        return true;
    }

    std::unique_ptr<ogfx::Buffer> buffer;

  private:
    RangeAllocator ranges;
    uint32_t live_ranges = 0;
};

struct VertexPage
{
    VertexPage(const ogfx::PhysicalDevice& physical, const ogfx::Device& device, VertexPageLayout input, uint32_t units,
               uint64_t budget)
        : layout(std::move(input)),
          storage(physical, device, ogfx::BufferUsage::Vertex, units, checked_size(layout, units), budget)
    {
        const uint64_t vertices = layout.vertex_offset(units);

        uint64_t base = 0;

        for (const auto& stream : layout.streams())
        {
            m_bindings.push_back({storage.buffer.get(), stream.binding, base});
            base = add(base, mul(vertices, stream.stride));
        }
    }

    bool allocate(uint32_t vertex_count, uint32_t& first_vertex)
    {
        uint32_t offset = 0;

        if (!storage.allocate(layout.allocation_count(vertex_count), offset))
            return false;

        first_vertex = static_cast<uint32_t>(layout.vertex_offset(offset));

        return true;
    }

    bool release(uint32_t first_vertex, uint32_t vertex_count)
    {
        if (first_vertex % layout.granularity() != 0)
            return false;

        return storage.release(first_vertex / layout.granularity(), layout.allocation_count(vertex_count));
    }

    uint64_t stream_base(uint32_t binding) const
    {
        for (const auto& stream : m_bindings)
            if (stream.binding == binding)
                return stream.offset;

        throw std::invalid_argument("Unknown vertex binding");
    }

    std::span<const ogfx::VertexBufferBindInfo> bindings() const { return m_bindings; }
    ogfx::Buffer& buffer() { return *storage.buffer; }
    const ogfx::Buffer& buffer() const { return *storage.buffer; }

    const VertexPageLayout layout;

  private:
    GeometryPage storage;

    std::vector<ogfx::VertexBufferBindInfo> m_bindings;

    static uint64_t checked_size(const VertexPageLayout& layout, uint32_t units)
    {
        if (units && layout.vertex_offset(units - 1) > (std::numeric_limits<int32_t>::max)())
            throw std::overflow_error("Vertex page exceeds indirect base vertex range");

        return layout.page_size(units);
    }
};

struct IndexPage
{
    IndexPage(const ogfx::PhysicalDevice& physical, const ogfx::Device& device, uint32_t index_capacity,
              uint64_t budget)
        : storage(physical, device, ogfx::BufferUsage::Index, index_capacity, byte_offset(index_capacity), budget)
    {
    }

    bool allocate(uint32_t index_count, uint32_t& first_index) { return storage.allocate(index_count, first_index); }

    bool release(uint32_t first_index, uint32_t index_count) { return storage.release(first_index, index_count); }

    static constexpr uint64_t byte_offset(uint32_t index) { return static_cast<uint64_t>(index) * sizeof(uint32_t); }

    ogfx::Buffer& buffer() { return *storage.buffer; }
    const ogfx::Buffer& buffer() const { return *storage.buffer; }

  private:
    GeometryPage storage;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_GEOMETRY_PAGE_HPP
