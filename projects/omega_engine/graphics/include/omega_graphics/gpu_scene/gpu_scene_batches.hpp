#ifndef OMEGA_GRAPHICS_GPU_SCENE_BATCHES_HPP
#define OMEGA_GRAPHICS_GPU_SCENE_BATCHES_HPP

#include <omega_graphics/gpu_scene/gpu_scene_instance_table.hpp>

#include <algorithm>
#include <compare>
#include <span>
#include <stdexcept>
#include <vector>

namespace omega
{

struct GpuSceneBatch
{
    uint32_t first_draw;
    uint32_t draw_count;
};

inline void build_scene_batches(std::span<GpuSceneDraw> draws, std::vector<GpuSceneBatch>& batches,
                                uint32_t max_draw_indirect_count)
{
    batches.clear();
    if (draws.empty())
        return;

    if (!max_draw_indirect_count || draws.size() > UINT32_MAX)
        throw std::length_error("Invalid indirect draw count");

    struct Key
    {
        uint32_t layout;
        const ogfx::VertexBufferBindInfo* streams;
        std::size_t stream_count;
        const ogfx::Buffer* indices;
        ogfx::IndexType index_type;

        bool operator==(const Key&) const = default;

        std::strong_ordering operator<=>(const Key& other) const
        {
            if (layout != other.layout)
                return layout <=> other.layout;
            if (streams != other.streams)
                return std::compare_three_way{}(streams, other.streams);
            if (stream_count != other.stream_count)
                return stream_count <=> other.stream_count;
            if (indices != other.indices)
                return std::compare_three_way{}(indices, other.indices);
            return index_type <=> other.index_type;
        }
    };

    const auto key = [](const GpuSceneDraw& draw)
    {
        const auto& mesh = *draw.mesh;
        const bool indexed = mesh.geometry.is_indexed();
        return Key{draw.layout_index, mesh.vertex_bindings.data(), mesh.vertex_bindings.size(),
                   indexed ? mesh.index_buffer : nullptr, indexed ? mesh.index_type : ogfx::IndexType::Undefined};
    };

    for (const auto& draw : draws)
        if (!draw.mesh || !draw.mesh->is_valid() || draw.layout_index == UINT32_MAX)
            throw std::invalid_argument("Invalid GPU scene draw");

    std::sort(draws.begin(), draws.end(),
              [&](const auto& a, const auto& b)
              {
                  const auto order = key(a) <=> key(b);
                  return order == 0 ? a.instance_index < b.instance_index : order < 0;
              });

    for (uint32_t i = 0; i < draws.size(); ++i)
    {
        if (batches.empty() || batches.back().draw_count == max_draw_indirect_count ||
            key(draws[i]) != key(draws[batches.back().first_draw]))
            batches.push_back({i, 1});
        else
            ++batches.back().draw_count;
    }
}

} // namespace omega

#endif // OMEGA_GRAPHICS_GPU_SCENE_BATCHES_HPP
