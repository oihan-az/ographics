#ifndef OMEGA_GRAPHICS_ASSET_VERTEX_PAGE_LAYOUT_HPP
#define OMEGA_GRAPHICS_ASSET_VERTEX_PAGE_LAYOUT_HPP

#include <omega_graphics/assets/core/checked_size.hpp>

#include <ogfx/commands/binding_commands.hpp>
#include <ogfx/vertex_input.hpp>

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace omega::asset_detail
{

struct VertexStreamLayout
{
    uint32_t binding = 0;
    uint32_t stride = 0;

    bool operator==(const VertexStreamLayout&) const = default;
};

class VertexPageLayout
{
  public:
    explicit VertexPageLayout(const ogfx::VertexInputStateDesc& input)
    {
        if (input.bindings.empty())
            throw std::invalid_argument("Vertex page requires at least one binding");

        m_streams.reserve(input.bindings.size());

        for (const auto& binding : input.bindings)
        {
            if (binding.input_rate != ogfx::VertexInputRate::Vertex || binding.stride == 0)
                throw std::invalid_argument("Invalid vertex page binding");

            m_streams.push_back({binding.binding, binding.stride});

            const uint32_t step = 4u / std::gcd(4u, binding.stride);

            m_granularity = std::lcm(m_granularity, step);
            m_vertex_size = add(m_vertex_size, binding.stride);
        }

        std::sort(m_streams.begin(), m_streams.end(),
                  [](const auto& a, const auto& b) { return a.binding < b.binding; });

        for (size_t i = 1; i < m_streams.size(); ++i)
        {
            if (m_streams[i - 1].binding == m_streams[i].binding)
                throw std::invalid_argument("Duplicate vertex page binding");
        }

        m_unit_size = mul(m_vertex_size, m_granularity);
    }

    std::vector<ogfx::VertexBufferBindInfo> make_bindings(const ogfx::Buffer* buffer, uint32_t units) const
    {
        std::vector<ogfx::VertexBufferBindInfo> bindings;
        bindings.reserve(m_streams.size());

        const uint64_t vertices = vertex_offset(units);
        uint64_t base = 0;

        for (const auto& stream : m_streams)
        {
            bindings.push_back({buffer, stream.binding, base});
            base = add(base, mul(vertices, stream.stride));
        }

        return bindings;
    }

    const std::vector<VertexStreamLayout>& streams() const { return m_streams; }

    uint32_t granularity() const { return m_granularity; }

    uint64_t vertex_size() const { return m_vertex_size; }

    uint64_t unit_size() const { return m_unit_size; }

    uint32_t allocation_count(uint32_t vertex_count) const
    {
        return vertex_count / m_granularity + static_cast<uint32_t>(vertex_count % m_granularity != 0);
    }

    uint64_t vertex_offset(uint32_t allocation_offset) const { return mul(allocation_offset, m_granularity); }

    uint64_t page_size(uint32_t unit_capacity) const { return mul(unit_capacity, m_unit_size); }

    bool operator==(const VertexPageLayout& other) const { return m_streams == other.m_streams; }

  private:
    std::vector<VertexStreamLayout> m_streams;

    uint32_t m_granularity = 1;
    uint64_t m_vertex_size = 0;
    uint64_t m_unit_size = 0;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_VERTEX_PAGE_LAYOUT_HPP
